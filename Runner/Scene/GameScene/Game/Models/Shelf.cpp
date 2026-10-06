#include "pch.h"
#include "Shelf.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <Effects.h>
#include <d3dcompiler.h>
#include <DirectXColors.h>
#pragma comment(lib, "d3dcompiler.lib")

/**
 * @brief 棚クラスのコンストラクタ。
 */
Shelf::Shelf()
{
}

/**
 * @brief 棚を初期化し、当たり判定の設定と共有モデルの読み込みを行います。
 */
void Shelf::Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                       DirectX::SimpleMath::Vector3 rotation)
{
    position.y += 0.07f;

    m_position = position;
    m_rotation = rotation;
https://gemini.google.com/app/0ee6ba9d9eed5de0?hl=ja
    // 当たり判定のサイズ（幅の半分, 高さの半分, 奥行きの半分）
    DirectX::XMFLOAT3 extents = DirectX::XMFLOAT3(1.0f, 1.5f, 0.5f);

    // 原点が底面にあるため、当たり判定の中心を高さの半分に合わせるオフセット
    DirectX::SimpleMath::Vector3 localCenterOffset(0.0f, extents.y, 0.0f);

    // 回転を考慮してワールド空間での実際の中心座標を計算する
    DirectX::SimpleMath::Matrix rotMat = DirectX::SimpleMath::Matrix::CreateRotationY(rotation.y);
    DirectX::SimpleMath::Vector3 worldOffset = DirectX::SimpleMath::Vector3::TransformNormal(localCenterOffset, rotMat);

    // コライダーの中心位置は 配置座標 ＋ オフセット
    DirectX::SimpleMath::Vector3 center = m_position + worldOffset;

    // クォータニオン（回転情報）の生成
    DirectX::XMVECTOR quat = DirectX::XMQuaternionRotationRollPitchYaw(rotation.x, rotation.y, rotation.z);
    DirectX::XMFLOAT4 orientation;
    DirectX::XMStoreFloat4(&orientation, quat);

    m_collider = DirectX::BoundingOrientedBox(center, extents, orientation);

    auto device = context.deviceResources.GetD3DDevice();
    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    m_model = ResourceManager::GetInstance().GetModelCMO(device, L"Resources/Models/shelf.cmo", fx);

    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    HRESULT hrVS = D3DReadFileToBlob(L"Resources/Shaders/ObjectVS.cso", vsBlob.GetAddressOf());
    if (SUCCEEDED(hrVS))
        device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                                   m_vertexShader.ReleaseAndGetAddressOf());

    HRESULT hrPS = D3DReadFileToBlob(L"Resources/Shaders/ObjectPS.cso", psBlob.GetAddressOf());
    if (SUCCEEDED(hrPS))
        device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                                  m_pixelShader.ReleaseAndGetAddressOf());

    if (SUCCEEDED(hrVS) && m_model)
    {
        const D3D11_INPUT_ELEMENT_DESC manualLayout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
             0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
             0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0}};
        device->CreateInputLayout(manualLayout, 5, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                                  m_inputLayout.ReleaseAndGetAddressOf());
    }

    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.ByteWidth = sizeof(TransformBufferData);
    device->CreateBuffer(&desc, nullptr, m_transformBuffer.ReleaseAndGetAddressOf());
    desc.ByteWidth = sizeof(LightBufferData);
    device->CreateBuffer(&desc, nullptr, m_lightBuffer.ReleaseAndGetAddressOf());
    desc.ByteWidth = sizeof(MaterialBuffer);
    device->CreateBuffer(&desc, nullptr, m_materialBuffer.ReleaseAndGetAddressOf());

    // デバッグ用の箱の生成
    m_debugBox = DirectX::GeometricPrimitive::CreateBox(context.deviceResources.GetD3DDeviceContext(),
                                                        DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f));
}

/**
 * @brief 棚の更新処理を行います。
 */
void Shelf::Update(GameContext& context)
{
    (void)context;
}

/**
 * @brief 棚を3D空間に描画します。
 */
void Shelf::Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                   float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                   DirectX::CXMMATRIX proj, bool showHitboxes)
{
    if (m_model)
    {
        auto deviceContext = context.deviceResources.GetD3DDeviceContext();
        DirectX::SimpleMath::Matrix world =
            DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z) *
            DirectX::SimpleMath::Matrix::CreateTranslation(m_position);

        TransformBufferData tb;
        tb.world = DirectX::XMMatrixTranspose(world);
        tb.view = DirectX::XMMatrixTranspose(view);
        tb.projection = DirectX::XMMatrixTranspose(proj);
        deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

        LightBufferData lb;
        lb.cameraPos = cameraPos;
        lb.parallaxScale = 0.0f;
        lb.torchPos = torchPos;
        lb.lightRange = torchRange;
        lb.lightColor = torchColor;
        lb.time = 0.0f;
        deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &lb, 0, 0);

        MaterialBuffer mat;
        mat.metallic = 0.0f;
        mat.smoothness = 0.1f;
        mat.lightIntensity = 2.0f;
        deviceContext->UpdateSubresource(m_materialBuffer.Get(), 0, nullptr, &mat, 0, 0);

        m_model->Draw(deviceContext, context.commonStates, world, view, proj, false,
                      [&]()
                      {
                          if (m_vertexShader)
                              deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
                          if (m_pixelShader)
                              deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);
                          if (m_inputLayout)
                              deviceContext->IASetInputLayout(m_inputLayout.Get());
                          ID3D11Buffer* buffers[] = {m_transformBuffer.Get(), m_lightBuffer.Get(),
                                                     m_materialBuffer.Get()};
                          deviceContext->VSSetConstantBuffers(0, 3, buffers);
                          deviceContext->PSSetConstantBuffers(0, 3, buffers);
                      });
    }

    // 当たり判定のデバッグ描画
    if (showHitboxes && m_debugBox)
    {
        auto debugWorld = DirectX::SimpleMath::Matrix::CreateScale(
                              m_collider.Extents.x * 2.0f, m_collider.Extents.y * 2.0f, m_collider.Extents.z * 2.0f) *
                          DirectX::SimpleMath::Matrix::CreateFromQuaternion(m_collider.Orientation) *
                          DirectX::SimpleMath::Matrix::CreateTranslation(m_collider.Center);

        m_debugBox->Draw(debugWorld, view, proj, DirectX::Colors::Orange, nullptr, true);
    }
}