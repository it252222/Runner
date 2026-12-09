#include "pch.h"
#include "Wall.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <d3dcompiler.h>
#include <cstring>

#pragma comment(lib, "d3dcompiler.lib")

namespace
{
    constexpr float HALF_SIZE = 2.0f;         // 壁の半分のサイズ
    constexpr float DEFAULT_PARALLAX = 0.03f; // 視差マッピングのデフォルトスケール

    const wchar_t* VS_PATH = L"Resources/Shaders/ObjectVS.cso";
    const wchar_t* PS_PATH = L"Resources/Shaders/WallPS.cso";

    const wchar_t* TEX_DIFFUSE = L"Resources/Textures/wall_diffuse.dds";
    const wchar_t* TEX_NORMAL = L"Resources/Textures/wall_normal.dds";
    const wchar_t* TEX_SPEC = L"Resources/Textures/SpecularMap.dds";
    const wchar_t* TEX_AO = L"Resources/Textures/AmbientOcclusionMap.dds";
    const wchar_t* TEX_DRIP = L"Resources/Textures/drip_mask.dds";
}

Wall::Wall() : m_parallaxScale(DEFAULT_PARALLAX)
{
}

/**
 * @brief 壁のモデルデータ、シェーダー、テクスチャを初期化する
 *
 * @param device リソースを生成するためのDirect3Dデバイス
 * @param context 描画命令を発行するためのデバイスコンテキスト
 */
void Wall::Initialize(ID3D11Device* device, ID3D11DeviceContext* /*context*/)
{
    m_hasCachedLightCB = false;
    float s = HALF_SIZE;

    // 平面上に配置された壁の1面を表す頂点群
    Vertex vertices[] = {
        {DirectX::XMFLOAT3(-s, s, 0.0f), DirectX::XMFLOAT2(0.0f, 0.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(s, s, 0.0f), DirectX::XMFLOAT2(1.0f, 0.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(-s, -s, 0.0f), DirectX::XMFLOAT2(0.0f, 1.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(-s, -s, 0.0f), DirectX::XMFLOAT2(0.0f, 1.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(s, s, 0.0f), DirectX::XMFLOAT2(1.0f, 0.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(s, -s, 0.0f), DirectX::XMFLOAT2(1.0f, 1.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
    };

    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = static_cast<UINT>(sizeof(vertices));
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit = {};
    vinit.pSysMem = vertices;
    device->CreateBuffer(&vbd, &vinit, m_vertexBuffer.ReleaseAndGetAddressOf());

    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    cbd.ByteWidth = static_cast<UINT>(sizeof(TransformConstantBuffer));
    device->CreateBuffer(&cbd, nullptr, m_transformCB.ReleaseAndGetAddressOf());

    cbd.ByteWidth = static_cast<UINT>(sizeof(LightConstantBuffer));
    device->CreateBuffer(&cbd, nullptr, m_lightCB.ReleaseAndGetAddressOf());

    // シェーダーの読み込みとレイアウト生成
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    if (FAILED(D3DReadFileToBlob(VS_PATH, vsBlob.GetAddressOf())))
    {
        OutputDebugStringW(L"エラー: 頂点シェーダーが見つかりません。\n");
        return;
    }
    device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                               m_vertexShader.ReleaseAndGetAddressOf());

    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    device->CreateInputLayout(layout, static_cast<UINT>(ARRAYSIZE(layout)), vsBlob->GetBufferPointer(),
                              vsBlob->GetBufferSize(), m_inputLayout.ReleaseAndGetAddressOf());

    if (FAILED(D3DReadFileToBlob(PS_PATH, psBlob.GetAddressOf())))
    {
        OutputDebugStringW(L"エラー: ピクセルシェーダーが見つかりません。\n");
        return;
    }
    device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                              m_pixelShader.ReleaseAndGetAddressOf());

    // テクスチャの取得
    auto& rm = ResourceManager::GetInstance();
    m_colorSRV = rm.GetTexture(device, TEX_DIFFUSE);
    m_normalSRV = rm.GetTexture(device, TEX_NORMAL);
    m_heightSRV = rm.GetTexture(device, TEX_SPEC);
    m_aoSRV = rm.GetTexture(device, TEX_AO);
    m_dripSRV = rm.GetTexture(device, TEX_DRIP);
}

/**
 * @brief 壁を3D空間に描画する
 *
 * @param gameContext ゲーム全体の共有データ
 * @param torchPos 松明のワールド座標
 * @param torchColor 松明の光の色
 * @param torchRange 松明の光の届く距離
 * @param cameraPos カメラのワールド座標
 * @param view ビュー行列
 * @param proj プロジェクション行列
 * @param world ワールド行列
 */
void Wall::Render(GameContext& gameContext, const DirectX::XMFLOAT3& /*torchPos*/,
                  const DirectX::XMFLOAT3& /*torchColor*/, float /*torchRange*/, const DirectX::XMFLOAT3& cameraPos,
                  DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, DirectX::CXMMATRIX world)
{
    if (!m_vertexBuffer || !m_transformCB || !m_lightCB || !m_colorSRV || !m_normalSRV || !m_heightSRV || !m_aoSRV ||
        !m_dripSRV)
        return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    D3D11_MAPPED_SUBRESOURCE mapped;

    if (SUCCEEDED(context->Map(m_transformCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
    {
        auto cb = static_cast<TransformConstantBuffer*>(mapped.pData);
        DirectX::XMStoreFloat4x4(&cb->world, DirectX::XMMatrixTranspose(world));
        DirectX::XMStoreFloat4x4(&cb->view, DirectX::XMMatrixTranspose(view));
        DirectX::XMStoreFloat4x4(&cb->projection, DirectX::XMMatrixTranspose(proj));
        context->Unmap(m_transformCB.Get(), 0);
    }

    // Light用定数バッファの構築と変化時のみのGPU転送
    LightConstantBuffer newLightCB = {};
    newLightCB.cameraPos = cameraPos;
    newLightCB.parallaxScale = m_parallaxScale;

    newLightCB.globalLightDir = gameContext.currentLightData.globalLightDir;
    newLightCB.globalLightIntensity = gameContext.currentLightData.globalLightIntensity;
    newLightCB.globalLightColor = gameContext.currentLightData.globalLightColor;
    newLightCB.ambientIntensity = gameContext.currentLightData.ambientIntensity;

    newLightCB.activeLightCount = gameContext.currentLightData.activeLightCount;
    newLightCB.padding = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    std::memcpy(newLightCB.localLights, gameContext.currentLightData.localLights, sizeof(newLightCB.localLights));

    // fogのデータ
    newLightCB.fogColor = gameContext.currentLightData.fogColor;
    newLightCB.fogStart = gameContext.currentLightData.fogStart;
    newLightCB.fogEnd = gameContext.currentLightData.fogEnd;
    newLightCB.fogEnabled = gameContext.currentLightData.fogEnabled;
    newLightCB.fogPadding = DirectX::XMFLOAT2(0.0f, 0.0f);

    if (!m_hasCachedLightCB || std::memcmp(&m_cachedLightCB, &newLightCB, sizeof(LightConstantBuffer)) != 0)
    {
        if (SUCCEEDED(context->Map(m_lightCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        {
            std::memcpy(mapped.pData, &newLightCB, sizeof(LightConstantBuffer));
            context->Unmap(m_lightCB.Get(), 0);
            m_cachedLightCB = newLightCB;
            m_hasCachedLightCB = true;
        }
    }

    // パイプラインステートの設定
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    ID3D11Buffer* vbs[] = {m_vertexBuffer.Get()};
    context->IASetVertexBuffers(0, 1, vbs, &stride, &offset);
    context->IASetInputLayout(m_inputLayout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // シェーダーと定数バッファのセット
    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    ID3D11Buffer* vsCbs[] = {m_transformCB.Get()};
    context->VSSetConstantBuffers(0, 1, vsCbs);

    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    ID3D11Buffer* psCbs[] = {m_transformCB.Get(), m_lightCB.Get()};
    context->PSSetConstantBuffers(0, 2, psCbs);

    // テクスチャのセット
    ID3D11ShaderResourceView* srvs[] = {m_colorSRV.Get(), m_normalSRV.Get(), m_heightSRV.Get(), m_aoSRV.Get(),
                                        m_dripSRV.Get()};
    context->PSSetShaderResources(0, 5, srvs);

    auto sampler = gameContext.commonStates.LinearWrap();
    ID3D11SamplerState* samplers[] = {sampler};
    context->PSSetSamplers(0, 1, samplers);

    // 描画実行
    context->Draw(6, 0);
}