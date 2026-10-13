#include "pch.h"
#include "Floor.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <d3dcompiler.h>

#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX::SimpleMath;

/**
 * @brief Floorクラスのコンストラクタ。
 */
Floor::Floor() : m_parallaxScale(0.03f), m_isCeiling(false)
{
}

/**
 * @brief 床（または天井）のモデルデータ、シェーダー、テクスチャを初期化します。
 * @param device リソースを生成するためのDirect3Dデバイス
 * @param context 描画命令を発行するためのデバイスコンテキスト
 * @param isCeiling 天井として配置するかどうかのフラグ
 */
void Floor::Initialize(ID3D11Device* device, ID3D11DeviceContext* context, bool isCeiling)
{
    (void)context;
    m_isCeiling = isCeiling;
    float h = 0.01f;

    Vertex vertices[] = {
        {Vector3(-2.0f, 0.0f, 2.0f), Vector2(0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, -2.0f), Vector2(1.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},

        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, -2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, -h, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, -h, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, -2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, -h, -2.0f), Vector2(1.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f)},

        {Vector3(2.0f, 0.0f, 2.0f), Vector2(0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, -h, 2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, -h, 2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, -h, 2.0f), Vector2(1.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f)},

        {Vector3(-2.0f, 0.0f, 2.0f), Vector2(0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(1.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, -h, 2.0f), Vector2(0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, -h, 2.0f), Vector2(0.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(1.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},
        {Vector3(-2.0f, -h, -2.0f), Vector2(1.0f, 1.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, -1.0f)},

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
    if (FAILED(D3DReadFileToBlob(L"Resources/Shaders/ObjectVS.cso", vsBlob.GetAddressOf())))
        return;
    device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                               m_vertexShader.GetAddressOf());

    if (FAILED(D3DReadFileToBlob(L"Resources/Shaders/FloorPS.cso", psBlob.GetAddressOf())))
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

    auto& rm = ResourceManager::GetInstance();
    m_colorSRV = rm.GetTexture(device, L"Resources/Textures/wall_diffuse.png");
    m_normalSRV = rm.GetTexture(device, L"Resources/Textures/wall_normal.png");
    m_heightSRV = rm.GetTexture(device, L"Resources/Textures/SpecularMap.png");
    m_aoSRV = rm.GetTexture(device, L"Resources/Textures/AmbientOcclusionMap.png");
}

/**
 * @brief 床を3D空間に描画します。
 * @param gameContext ゲーム全体の共有データ
 * @param torchPos 松明のワールド座標
 * @param torchColor 松明の光の色
 * @param torchRange 松明の光の届く距離
 * @param cameraPos カメラのワールド座標
 * @param view ビュー行列
 * @param proj プロジェクション行列
 * @param world ワールド行列
 */
void Floor::Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                   float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                   DirectX::CXMMATRIX proj, DirectX::CXMMATRIX world)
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
        auto cb = static_cast<LightConstantBuffer*>(mappedResource.pData);
        cb->cameraPos = cameraPos;
        cb->parallaxScale = m_parallaxScale;

        // gameContextから最新のローカルライト（LightComponent）の情報を適用
        cb->globalLightDir = gameContext.currentLightData.globalLightDir;
        cb->globalLightIntensity = gameContext.currentLightData.globalLightIntensity;
        cb->globalLightColor = gameContext.currentLightData.globalLightColor;
        cb->ambientIntensity = gameContext.currentLightData.ambientIntensity;

        cb->localLightPos = gameContext.currentLightData.localLightPos;
        cb->localLightRange = gameContext.currentLightData.localLightRange;
        cb->localLightColor = gameContext.currentLightData.localLightColor;
        cb->localLightIntensity = gameContext.currentLightData.localLightIntensity;

        cb->localLightDir = gameContext.currentLightData.localLightDir;
        cb->localLightType = gameContext.currentLightData.localLightType;
        cb->spotInnerAngle = gameContext.currentLightData.spotInnerAngle;
        cb->spotOuterAngle = gameContext.currentLightData.spotOuterAngle;
        cb->padding2 = DirectX::XMFLOAT2(0, 0);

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

    // カメラの向き（View行列）を取得するため、ピクセルシェーダーにも TransformBuffer を渡す
    ID3D11Buffer* psCbs[] = {m_transformCB.Get(), m_lightCB.Get()};
    context->PSSetConstantBuffers(0, 2, psCbs);

    ID3D11ShaderResourceView* srvs[] = {m_colorSRV.Get(), m_normalSRV.Get(), m_heightSRV.Get(), m_aoSRV.Get()};
    context->PSSetShaderResources(0, 4, srvs);

    auto sampler = gameContext.commonStates.LinearWrap();
    context->PSSetSamplers(0, 1, &sampler);

    context->Draw(30, 0);
}