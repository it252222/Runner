#include "pch.h"
#include "Floor.h"
#include <d3dcompiler.h>
#include <WICTextureLoader.h>
#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX::SimpleMath;

/**
 * @brief Floorクラスのコンストラクタ。視差マッピングのスケール等の初期値を設定します。
 */
Floor::Floor() : m_parallaxScale(0.03f), m_isCeiling(false)
{
}

/**
 * @brief 床または天井のモデルデータ、シェーダー、テクスチャを初期化します。
 * @param device リソースを生成するためのDirect3Dデバイス
 * @param context 描画命令を発行するためのデバイスコンテキスト
 * @param isCeiling trueの場合は天井モードとして初期化し、水たまりの表現を無効化します。
 */
void Floor::Initialize(ID3D11Device* device, ID3D11DeviceContext* context, bool isCeiling)
{
    (void)context;
    m_isCeiling = isCeiling;

    float h = 0.01f; // 床の厚みを追加して重厚感を出す

    Vertex vertices[] = {
        // 上面 (y = 0.0f)
        {Vector3(-2.0f, 0.0f, 2.0f), Vector2(0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, -2.0f), Vector2(1.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},

        // 前面 (z = -2.0f) - 階段下から見える断面
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, -2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, -h, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, -h, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, -2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, -h, -2.0f), Vector2(1.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},

        // 後面 (z = 2.0f)
        {Vector3(2.0f, 0.0f, 2.0f), Vector2(0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, -h, 2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, -h, 2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, -h, 2.0f), Vector2(1.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},

        // 左面 (x = -2.0f)
        {Vector3(-2.0f, 0.0f, 2.0f), Vector2(0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(1.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, -h, 2.0f), Vector2(0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, -h, 2.0f), Vector2(0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(1.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, -h, -2.0f), Vector2(1.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},

        // 右面 (x = 2.0f)
        {Vector3(2.0f, 0.0f, -2.0f), Vector2(0.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f)},
        {Vector3(2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f)},
        {Vector3(2.0f, -h, -2.0f), Vector2(0.0f, 1.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f)},
        {Vector3(2.0f, -h, -2.0f), Vector2(0.0f, 1.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f)},
        {Vector3(2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f)},
        {Vector3(2.0f, -h, 2.0f), Vector2(1.0f, 1.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f)},
    };

    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = sizeof(vertices);
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit = {vertices};
    device->CreateBuffer(&vbd, &vinit, m_vertexBuffer.GetAddressOf());

    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    cbd.ByteWidth = sizeof(TransformConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_transformCB.GetAddressOf());
    cbd.ByteWidth = sizeof(LightConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_lightCB.GetAddressOf());

    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    HRESULT hr = D3DReadFileToBlob(L"Resources/Shaders/ObjectVS.cso", vsBlob.GetAddressOf());
    if (FAILED(hr))
        return;
    device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                               m_vertexShader.GetAddressOf());

    hr = D3DReadFileToBlob(L"Resources/Shaders/FloorPS.cso", psBlob.GetAddressOf());
    if (FAILED(hr))
        return;
    device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                              m_pixelShader.GetAddressOf());

    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    device->CreateInputLayout(layout, ARRAYSIZE(layout), vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                              m_inputLayout.GetAddressOf());

    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/wall_diffuse.png", nullptr,
                                      m_colorSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/wall_normal.png", nullptr,
                                      m_normalSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/DisplacementMap.png", nullptr,
                                      m_heightSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/AmbientOcclusionMap.png", nullptr,
                                      m_aoSRV.GetAddressOf());

    if (!m_isCeiling)
    {
        DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/puddle_mask (2).png", nullptr,
                                          m_puddleMaskSRV.GetAddressOf());
    }
}

/**
 * @brief 床または天井を3D空間に描画します。
 * @param gameContext ゲーム全体の共有データ
 * @param reflectionSRV 動的に生成された反射テクスチャへのポインタ（天井の場合は不要）
 */
void Floor::Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                   float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                   DirectX::CXMMATRIX proj, DirectX::CXMMATRIX world, ID3D11ShaderResourceView* reflectionSRV)
{
    if (!m_vertexBuffer || !m_transformCB || !m_lightCB || !m_colorSRV || !m_normalSRV || !m_heightSRV || !m_aoSRV)
        return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    D3D11_MAPPED_SUBRESOURCE mappedResource;
    if (SUCCEEDED(context->Map(m_transformCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource)))
    {
        auto cb = reinterpret_cast<TransformConstantBuffer*>(mappedResource.pData);
        DirectX::XMStoreFloat4x4(&cb->world, DirectX::XMMatrixTranspose(world));
        DirectX::XMStoreFloat4x4(&cb->view, DirectX::XMMatrixTranspose(view));
        DirectX::XMStoreFloat4x4(&cb->projection, DirectX::XMMatrixTranspose(proj));
        context->Unmap(m_transformCB.Get(), 0);
    }

    if (SUCCEEDED(context->Map(m_lightCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource)))
    {
        auto cb = reinterpret_cast<LightConstantBuffer*>(mappedResource.pData);
        cb->cameraPos = cameraPos;
        cb->parallaxScale = m_parallaxScale;
        cb->torchPos = torchPos;
        cb->lightRange = torchRange;
        cb->lightColor = torchColor;
        cb->time = static_cast<float>(gameContext.timer.GetTotalSeconds());
        context->Unmap(m_lightCB.Get(), 0);
    }

    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    context->IASetInputLayout(m_inputLayout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);
    context->RSSetState(gameContext.commonStates.CullCounterClockwise());

    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, m_transformCB.GetAddressOf());

    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    context->PSSetConstantBuffers(1, 1, m_lightCB.GetAddressOf());

    ID3D11ShaderResourceView* srvs[] = {m_colorSRV.Get(),
                                        m_normalSRV.Get(),
                                        m_heightSRV.Get(),
                                        m_aoSRV.Get(),
                                        m_isCeiling ? nullptr : reflectionSRV,
                                        m_isCeiling ? nullptr : m_puddleMaskSRV.Get()};
    context->PSSetShaderResources(0, 6, srvs);

    auto sampler = gameContext.commonStates.LinearWrap();
    context->PSSetSamplers(0, 1, &sampler);

    // 厚みを持たせたため、描画する頂点数を 6 から 30 に変更
    context->Draw(30, 0);
}