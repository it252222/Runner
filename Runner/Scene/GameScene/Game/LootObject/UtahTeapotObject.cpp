#include "pch.h"
#include "UtahTeapotObject.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <Effects.h>
#include <d3dcompiler.h>

#pragma comment(lib, "d3dcompiler.lib")

/**
 * @brief ティーポットオブジェクトを初期化し、SDKMESH形式のモデルを読み込みます。
 *
 * @param context ゲームコンテキスト
 * @param position 配置するワールド座標
 * @param rotation 初期状態の回転角
 *
 * @return なし
 */
void UtahTeapotObject::Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                                  DirectX::SimpleMath::Vector3 rotation)
{
    m_position = position;
    m_rotation = rotation;

    // スフィアコライダーを追加
    auto* collider = AddComponent<SphereColliderComponent>();
    collider->radius = 0.35f;
    collider->offset = {0.0f, 0.2f, 0.0f};

    auto device = context.deviceResources.GetD3DDevice();
    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    auto& rm = ResourceManager::GetInstance();
    m_model = rm.GetModel(device, L"Resources/Models/Utah_Teapot.sdkmesh", fx);

    // シェーダーの読み込み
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
        device->CreateInputLayout(manualLayout, static_cast<UINT>(ARRAYSIZE(manualLayout)), vsBlob->GetBufferPointer(),
                                  vsBlob->GetBufferSize(), m_inputLayout.ReleaseAndGetAddressOf());
    }

    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    desc.ByteWidth = sizeof(TransformBufferData);
    device->CreateBuffer(&desc, nullptr, m_transformBuffer.ReleaseAndGetAddressOf());

    desc.ByteWidth = sizeof(LightBufferData);
    device->CreateBuffer(&desc, nullptr, m_lightBuffer.ReleaseAndGetAddressOf());

    // 材質の定数バッファを初期データ付きで生成
    MaterialBuffer mat = {};
    mat.metallic = 0.4f;
    mat.smoothness = 0.3f;
    mat.lightIntensity = 10.0f;
    D3D11_SUBRESOURCE_DATA matInitData = {};
    matInitData.pSysMem = &mat;
    desc.ByteWidth = sizeof(MaterialBuffer);
    device->CreateBuffer(&desc, &matInitData, m_materialBuffer.ReleaseAndGetAddressOf());
}

/**
 * @brief ティーポットオブジェクトを3D空間に描画します。
 *
 * @param context ゲームコンテキスト
 * @param cameraPos カメラのワールド座標
 * @param view ビュー行列
 * @param proj プロジェクション行列
 * @param showHitboxes デバッグ用のヒットボックスを表示するかどうかのフラグ
 *
 * @return なし
 */
void UtahTeapotObject::Render(GameContext& context, const DirectX::XMFLOAT3& /*cameraPos*/, DirectX::CXMMATRIX view,
                              DirectX::CXMMATRIX proj, bool showHitboxes)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    if (m_model)
    {
        auto scale = DirectX::SimpleMath::Matrix::CreateScale(0.15f, 0.15f, 0.15f);
        auto rot = DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z);
        auto pos = DirectX::SimpleMath::Matrix::CreateTranslation(m_position);
        DirectX::SimpleMath::Matrix world = scale * rot * pos;

        TransformBufferData tb = {};
        tb.world = DirectX::XMMatrixTranspose(world);
        tb.view = DirectX::XMMatrixTranspose(view);
        tb.projection = DirectX::XMMatrixTranspose(proj);
        deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

        deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &context.currentLightData, 0, 0);

        m_model->Draw(deviceContext, context.commonStates, world, view, proj, false,
                      [&]()
                      {
                          deviceContext->RSSetState(context.commonStates.CullCounterClockwise());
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

    if (showHitboxes)
    {
        if (!m_debugSphere)
        {
            m_debugSphere = DirectX::GeometricPrimitive::CreateSphere(deviceContext, 1.0f);
        }

        auto* collider = GetComponent<SphereColliderComponent>();
        if (m_debugSphere && collider && collider->enabled)
        {
            DirectX::BoundingSphere sphere = collider->GetWorldSphere(m_position);
            auto debugWorld = DirectX::SimpleMath::Matrix::CreateScale(sphere.Radius * 2.0f) *
                              DirectX::SimpleMath::Matrix::CreateTranslation(sphere.Center);

            m_debugSphere->Draw(debugWorld, view, proj, DirectX::Colors::Yellow, nullptr, true);
        }
    }
}