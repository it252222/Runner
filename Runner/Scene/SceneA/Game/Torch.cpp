// Torch.cpp
#include "pch.h"
#include "Torch.h"

Torch::Torch() : m_position(0.0f, 0.0f, -2.0f), m_color(1.0f, 0.6f, 0.2f), m_range(5.0f)
{
}

void Torch::Initialize(GameContext& context)
{
    // デバイスとコンテキストの取得
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // 球体モデルの作成
    m_shape = DirectX::GeometricPrimitive::CreateSphere(deviceContext, 0.2f);

    // =========================================================
    // ★追加：発光体（陰影なし）として描画するためのエフェクト設定
    // =========================================================
    m_effect = std::make_unique<DirectX::BasicEffect>(device);
    m_effect->SetLightingEnabled(false); // ライト（陰影）を無効化してベタ塗りにする

    // 松明の色（オレンジ）を設定
    m_effect->SetDiffuseColor(DirectX::XMVectorSet(m_color.x, m_color.y, m_color.z, 1.0f));

    // 球体とエフェクトを繋ぐためのインプットレイアウトを作成
    void const* shaderByteCode;
    size_t byteCodeLength;
    m_effect->GetVertexShaderBytecode(&shaderByteCode, &byteCodeLength);
    device->CreateInputLayout(DirectX::GeometricPrimitive::VertexType::InputElements,
                              DirectX::GeometricPrimitive::VertexType::InputElementCount, shaderByteCode,
                              byteCodeLength, m_inputLayout.GetAddressOf());
}

void Torch::Update(GameContext& context)
{
    float speed = 2.0f * float(context.timer.GetElapsedSeconds());
    auto state = DirectX::Keyboard::Get().GetState();

    if (state.I)
        m_position.z += speed;
    if (state.K)
        m_position.z -= speed;
    if (state.J)
        m_position.x -= speed;
    if (state.L)
        m_position.x += speed;
    if (state.U)
        m_position.y += speed;
    if (state.O)
        m_position.y -= speed;
}

void Torch::DrawDebug(DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    // ★変更：カスタムエフェクトを使って描画する
    if (m_shape && m_effect)
    {
        DirectX::XMMATRIX world = DirectX::XMMatrixTranslation(m_position.x, m_position.y, m_position.z);

        // エフェクトに行列を渡す
        m_effect->SetWorld(world);
        m_effect->SetView(view);
        m_effect->SetProjection(proj);

        // 用意した陰影なしのエフェクトを適用して描画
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