#include "pch.h"
#include "Torch.h"
#include <cstdlib>

/**
 * @brief Torchクラスのコンストラクタ。光源の位置、色、影響範囲を初期化します。
 */
Torch::Torch()
    : m_position(0.0f, 0.0f, 2.0f), m_color(0.9f, 0.95f, 1.0f) // 研究所に合う青白いLEDカラー
      ,
      m_range(15.0f) // 懐中電灯なので少し遠くまで照らすように拡張
{
}

/**
 * @brief 懐中電灯の発光部分の描画用モデル・シェーダーを初期化します。
 * @param context ゲーム全体の共有データ
 */
void Torch::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // 懐中電灯のレンズ（発光点）として小さな球を作成
    m_shape = DirectX::GeometricPrimitive::CreateSphere(deviceContext, 0.05f);

    m_effect = std::make_unique<DirectX::BasicEffect>(device);
    m_effect->SetLightingEnabled(false);
    m_effect->SetDiffuseColor(DirectX::XMVectorSet(m_color.x, m_color.y, m_color.z, 1.0f));

    void const* shaderByteCode;
    size_t byteCodeLength;
    m_effect->GetVertexShaderBytecode(&shaderByteCode, &byteCodeLength);
    device->CreateInputLayout(DirectX::GeometricPrimitive::VertexType::InputElements,
                              DirectX::GeometricPrimitive::VertexType::InputElementCount, shaderByteCode,
                              byteCodeLength, m_inputLayout.GetAddressOf());
}

/**
 * @brief 更新処理。懐中電灯のため、松明のパーティクル発生処理は削除されています。
 * @param context ゲーム全体の共有データ
 */
void Torch::Update(GameContext& context)
{
    // パーティクル処理は不要になったため空にしています
    (void)context;
}

/**
 * @brief 懐中電灯の発光点（レンズ部分）を描画します。
 * @param view ビュー行列
 * @param proj プロジェクション行列
 */
void Torch::DrawDebug(DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    if (m_shape && m_effect)
    {
        DirectX::XMMATRIX world = DirectX::XMMatrixTranslation(m_position.x, m_position.y, m_position.z);
        m_effect->SetDiffuseColor(DirectX::XMVectorSet(m_color.x, m_color.y, m_color.z, 1.0f));
        m_effect->SetWorld(world);
        m_effect->SetView(view);
        m_effect->SetProjection(proj);
        m_shape->Draw(m_effect.get(), m_inputLayout.Get());
    }
}

DirectX::XMFLOAT3 Torch::GetPosition() const
{
    return m_position;
}
DirectX::XMFLOAT3 Torch::GetColor() const
{
    return m_color;
}
float Torch::GetRange() const
{
    return m_range;
}