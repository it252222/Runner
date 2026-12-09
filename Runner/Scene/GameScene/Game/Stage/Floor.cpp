#include "pch.h"
#include "Floor.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <d3dcompiler.h>
#include <cstring>

#pragma comment(lib, "d3dcompiler.lib")

namespace
{
    constexpr float TILE_HALF_SIZE = 2.0f;    // 床タイルの半分のサイズ
    constexpr float TILE_THICKNESS = 0.01f;   // タイルの厚み
    constexpr float DEFAULT_PARALLAX = 0.03f; // 視差マッピングのデフォルトスケール

    const wchar_t* VS_PATH = L"Resources/Shaders/ObjectVS.cso";
    const wchar_t* PS_PATH = L"Resources/Shaders/FloorPS.cso";

    const wchar_t* TEX_DIFFUSE = L"Resources/Textures/wall_diffuse.dds";
    const wchar_t* TEX_NORMAL = L"Resources/Textures/wall_normal.dds";
    const wchar_t* TEX_SPEC = L"Resources/Textures/SpecularMap.dds";
    const wchar_t* TEX_AO = L"Resources/Textures/AmbientOcclusionMap.dds";
}

Floor::Floor() : m_parallaxScale(DEFAULT_PARALLAX), m_isCeiling(false)
{
}

/**
 * @brief 床のモデルデータ、シェーダー、テクスチャを初期化する
 *
 * @param device リソースを生成するためのDirect3Dデバイス
 * @param context 描画命令を発行するためのデバイスコンテキスト
 * @param isCeiling 天井として配置するかどうかのフラグ
 */
void Floor::Initialize(ID3D11Device* device, ID3D11DeviceContext* /*context*/, bool isCeiling)
{
    m_isCeiling = isCeiling;
    m_hasCachedLightCB = false;
    float h = TILE_THICKNESS;
    float s = TILE_HALF_SIZE;

    // 床の上面、底面、側面の各面を構成する頂点データ
    Vertex vertices[] = {
        // 上面
        {DirectX::SimpleMath::Vector3(-s, 0.0f, s), DirectX::SimpleMath::Vector2(0.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, 1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, 0.0f, s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, 1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(-s, 0.0f, -s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, 1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(-s, 0.0f, -s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, 1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, 0.0f, s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, 1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, 0.0f, -s), DirectX::SimpleMath::Vector2(1.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, 1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},

        // 底面
        {DirectX::SimpleMath::Vector3(-s, -h, -s), DirectX::SimpleMath::Vector2(0.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, -1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, -h, -s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, -1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(-s, -h, s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, -1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(-s, -h, s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, -1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, -h, -s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, -1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, -h, s), DirectX::SimpleMath::Vector2(1.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, -1.0f, 0.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},

        // 手前側面
        {DirectX::SimpleMath::Vector3(-s, 0.0f, -s), DirectX::SimpleMath::Vector2(0.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, 0.0f, -s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(-s, -h, -s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(-s, -h, -s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, 0.0f, -s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, -h, -s), DirectX::SimpleMath::Vector2(1.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f), DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f)},

        // 奥側面
        {DirectX::SimpleMath::Vector3(s, 0.0f, s), DirectX::SimpleMath::Vector2(0.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f), DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(-s, 0.0f, s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f), DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, -h, s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f), DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(s, -h, s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f), DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(-s, 0.0f, s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f), DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(-s, -h, s), DirectX::SimpleMath::Vector2(1.0f, 1.0f),
         DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f), DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f)},

        // 左側面
        {DirectX::SimpleMath::Vector3(-s, 0.0f, s), DirectX::SimpleMath::Vector2(0.0f, 0.0f),
         DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f)},
        {DirectX::SimpleMath::Vector3(-s, 0.0f, -s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f)},
        {DirectX::SimpleMath::Vector3(-s, -h, s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f)},
        {DirectX::SimpleMath::Vector3(-s, -h, s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f)},
        {DirectX::SimpleMath::Vector3(-s, 0.0f, -s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f)},
        {DirectX::SimpleMath::Vector3(-s, -h, -s), DirectX::SimpleMath::Vector2(1.0f, 1.0f),
         DirectX::SimpleMath::Vector3(-1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, -1.0f)},

        // 右側面
        {DirectX::SimpleMath::Vector3(s, 0.0f, -s), DirectX::SimpleMath::Vector2(0.0f, 0.0f),
         DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f)},
        {DirectX::SimpleMath::Vector3(s, 0.0f, s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f)},
        {DirectX::SimpleMath::Vector3(s, -h, -s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f)},
        {DirectX::SimpleMath::Vector3(s, -h, -s), DirectX::SimpleMath::Vector2(0.0f, 1.0f),
         DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f)},
        {DirectX::SimpleMath::Vector3(s, 0.0f, s), DirectX::SimpleMath::Vector2(1.0f, 0.0f),
         DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f)},
        {DirectX::SimpleMath::Vector3(s, -h, s), DirectX::SimpleMath::Vector2(1.0f, 1.0f),
         DirectX::SimpleMath::Vector3(1.0f, 0.0f, 0.0f), DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f)},
    };

    // 頂点バッファの生成
    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = sizeof(vertices);
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit = {vertices};
    device->CreateBuffer(&vbd, &vinit, m_vertexBuffer.ReleaseAndGetAddressOf());

    // 定数バッファの生成
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    cbd.ByteWidth = sizeof(TransformConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_transformCB.ReleaseAndGetAddressOf());

    cbd.ByteWidth = sizeof(LightConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_lightCB.ReleaseAndGetAddressOf());

    // シェーダーの読み込み
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    if (FAILED(D3DReadFileToBlob(VS_PATH, vsBlob.GetAddressOf())))
        return;
    device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                               m_vertexShader.ReleaseAndGetAddressOf());

    if (FAILED(D3DReadFileToBlob(PS_PATH, psBlob.GetAddressOf())))
        return;
    device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                              m_pixelShader.ReleaseAndGetAddressOf());

    // 頂点レイアウトの定義
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    device->CreateInputLayout(layout, ARRAYSIZE(layout), vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                              m_inputLayout.ReleaseAndGetAddressOf());

    // テクスチャの取得
    auto& rm = ResourceManager::GetInstance();
    m_colorSRV = rm.GetTexture(device, TEX_DIFFUSE);
    m_normalSRV = rm.GetTexture(device, TEX_NORMAL);
    m_heightSRV = rm.GetTexture(device, TEX_SPEC);
    m_aoSRV = rm.GetTexture(device, TEX_AO);
}

/**
 * @brief 床を3D空間に描画する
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
void Floor::Render(GameContext& gameContext, const DirectX::XMFLOAT3& /*torchPos*/,
                   const DirectX::XMFLOAT3& /*torchColor*/, float /*torchRange*/, const DirectX::XMFLOAT3& cameraPos,
                   DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, DirectX::CXMMATRIX world)
{
    if (!m_vertexBuffer || !m_transformCB || !m_lightCB || !m_colorSRV || !m_normalSRV || !m_heightSRV || !m_aoSRV)
        return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    D3D11_MAPPED_SUBRESOURCE mappedResource;

    // Transform用定数バッファの更新
    if (SUCCEEDED(context->Map(m_transformCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource)))
    {
        auto cb = reinterpret_cast<TransformConstantBuffer*>(mappedResource.pData);
        DirectX::XMStoreFloat4x4(&cb->world, DirectX::XMMatrixTranspose(world));
        DirectX::XMStoreFloat4x4(&cb->view, DirectX::XMMatrixTranspose(view));
        DirectX::XMStoreFloat4x4(&cb->projection, DirectX::XMMatrixTranspose(proj));
        context->Unmap(m_transformCB.Get(), 0);
    }

    // Light用定数バッファの構築と変化時のみのGPU転送
    LightConstantBuffer newLightCB = {};
    newLightCB.cameraPos = cameraPos;
    newLightCB.parallaxScale = m_parallaxScale;

    // グローバルライトの適用
    newLightCB.globalLightDir = gameContext.currentLightData.globalLightDir;
    newLightCB.globalLightIntensity = gameContext.currentLightData.globalLightIntensity;
    newLightCB.globalLightColor = gameContext.currentLightData.globalLightColor;
    newLightCB.ambientIntensity = gameContext.currentLightData.ambientIntensity;

    // 動的ライト情報のコピー
    newLightCB.activeLightCount = gameContext.currentLightData.activeLightCount;
    newLightCB.padding = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    std::memcpy(newLightCB.localLights, gameContext.currentLightData.localLights, sizeof(newLightCB.localLights));

    newLightCB.fogColor = gameContext.currentLightData.fogColor;
    newLightCB.fogStart = gameContext.currentLightData.fogStart;
    newLightCB.fogEnd = gameContext.currentLightData.fogEnd;
    newLightCB.fogEnabled = gameContext.currentLightData.fogEnabled;
    newLightCB.fogPadding = DirectX::XMFLOAT2(0.0f, 0.0f);

    if (!m_hasCachedLightCB || std::memcmp(&m_cachedLightCB, &newLightCB, sizeof(LightConstantBuffer)) != 0)
    {
        if (SUCCEEDED(context->Map(m_lightCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource)))
        {
            std::memcpy(mappedResource.pData, &newLightCB, sizeof(LightConstantBuffer));
            context->Unmap(m_lightCB.Get(), 0);
            m_cachedLightCB = newLightCB;
            m_hasCachedLightCB = true;
        }
    }

    // 頂点バッファとレイアウトのセット
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    context->IASetInputLayout(m_inputLayout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // 描画ステートのセット
    context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);
    context->RSSetState(gameContext.commonStates.CullCounterClockwise());

    // シェーダーと定数バッファのバインド
    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, m_transformCB.GetAddressOf());

    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    ID3D11Buffer* psCbs[] = {m_transformCB.Get(), m_lightCB.Get()};
    context->PSSetConstantBuffers(0, 2, psCbs);

    // テクスチャとサンプラーのバインド
    ID3D11ShaderResourceView* srvs[] = {m_colorSRV.Get(), m_normalSRV.Get(), m_heightSRV.Get(), m_aoSRV.Get()};
    context->PSSetShaderResources(0, 4, srvs);

    auto sampler = gameContext.commonStates.LinearWrap();
    context->PSSetSamplers(0, 1, &sampler);

    // 描画実行
    context->Draw(30, 0);
}