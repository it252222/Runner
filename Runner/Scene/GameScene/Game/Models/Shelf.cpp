#include "pch.h"
#include "Shelf.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <Effects.h>
#include <d3dcompiler.h>
#include <DirectXColors.h>

#pragma comment(lib, "d3dcompiler.lib")

/**
 * @brief 棚を初期化し、当たり判定の設定、シェーダーの読み込み、モデルの取得を行う
 * 
 * @param context ゲーム全体の共有データ
 * @param position 配置するワールド座標
 * @param rotation 回転角度
 */
void Shelf::Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                       DirectX::SimpleMath::Vector3 rotation)
{
    position.y += 0.07f; // 床に埋もれないようにわずかに高さを調整

    m_position = position;
    m_rotation = rotation;

    // 当たり判定用コンポーネントを追加してサイズを設定
    auto* collider = AddComponent<BoxColliderComponent>();
    collider->extents = {1.0f, 1.5f, 0.5f}; // 当たり判定の広がり
    collider->offset = {0.0f, 1.5f, 0.0f};  // 底面を基準としたオフセット位置

    auto device = context.deviceResources.GetD3DDevice();
    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    // リソースマネージャーから棚の3Dモデルを取得
    m_model = ResourceManager::GetInstance().GetModelCMO(device, L"Resources/Models/shelf.cmo", fx);

    // シェーダーバイナリの読み込み
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    HRESULT hrVS = D3DReadFileToBlob(L"Resources/Shaders/ObjectVS.cso", vsBlob.GetAddressOf());
    if (SUCCEEDED(hrVS))
        device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                                   m_vertexShader.ReleaseAndGetAddressOf());

    HRESULT hrPS = D3DReadFileToBlob(L"Resources/Shaders/ObjectPS.cso", psBlob.GetAddressOf());
    if (SUCCEEDED(hrPS))
        device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                                  m_pixelShader.ReleaseAndGetAddressOf());

    // 頂点レイアウトの構築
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

    // 各種定数バッファの生成
    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    desc.ByteWidth = sizeof(TransformBufferData);
    device->CreateBuffer(&desc, nullptr, m_transformBuffer.ReleaseAndGetAddressOf());

    desc.ByteWidth = sizeof(LightBufferData);
    device->CreateBuffer(&desc, nullptr, m_lightBuffer.ReleaseAndGetAddressOf());

    desc.ByteWidth = sizeof(MaterialBuffer);
    device->CreateBuffer(&desc, nullptr, m_materialBuffer.ReleaseAndGetAddressOf());

    // 当たり判定確認用のデバッグボックスを生成
    m_debugBox = DirectX::GeometricPrimitive::CreateBox(context.deviceResources.GetD3DDeviceContext(),
                                                        DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f));
}

/**
 * @brief 棚の3Dモデルを描画し、ヒットボックス表示が有効な場合は当たり判定の枠を描画します。
 */
void Shelf::Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                   float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                   DirectX::CXMMATRIX proj, bool showHitboxes)
{
    if (m_model)
    {
        auto deviceContext = context.deviceResources.GetD3DDeviceContext();

        // ワールド変換行列の構築（回転・平行移動の合成）
        DirectX::SimpleMath::Matrix world =
            DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z) *
            DirectX::SimpleMath::Matrix::CreateTranslation(m_position);

        // 座標変換定数バッファの更新
        TransformBufferData tb;
        tb.world = DirectX::XMMatrixTranspose(world);
        tb.view = DirectX::XMMatrixTranspose(view);
        tb.projection = DirectX::XMMatrixTranspose(proj);
        deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

        // ライティング定数バッファの更新
        LightBufferData lb = context.currentLightData;
        deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &lb, 0, 0);

        // マテリアル定数バッファの更新
        MaterialBuffer mat;
        mat.metallic = 0.0f;
        mat.smoothness = 0.1f;
        mat.lightIntensity = 2.0f;
        deviceContext->UpdateSubresource(m_materialBuffer.Get(), 0, nullptr, &mat, 0, 0);

        // モデルの描画実行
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
        auto* collider = GetComponent<BoxColliderComponent>();
        if (collider && collider->enabled)
        {
            DirectX::BoundingBox box = collider->GetWorldBox(m_position);

            auto debugWorld =
                DirectX::SimpleMath::Matrix::CreateScale(box.Extents.x * 2.0f, box.Extents.y * 2.0f,
                                                         box.Extents.z * 2.0f) *
                DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z) *
                DirectX::SimpleMath::Matrix::CreateTranslation(box.Center);

            m_debugBox->Draw(debugWorld, view, proj, DirectX::Colors::Orange, nullptr, true);
        }
    }
}