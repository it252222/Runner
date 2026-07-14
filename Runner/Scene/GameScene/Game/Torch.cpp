#include "pch.h"
#include "Torch.h"
#include <cstdlib>

/**
 * @brief Torchクラスのコンストラクタ。光源の位置、色、影響範囲を初期化します。
 */
Torch::Torch() 
    : m_position(0.0f, 0.0f, 2.0f)
    , m_color(1.0f, 0.6f, 0.2f)
    , m_range(10.0f)
{
}

/**
 * @brief 松明本体と炎パーティクルの描画用モデル・シェーダーを初期化します。
 * @param context ゲーム全体の共有データ
 */
void Torch::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    m_shape = DirectX::GeometricPrimitive::CreateSphere(deviceContext, 0.2f);
    m_flameShape = DirectX::GeometricPrimitive::CreateBox(deviceContext, DirectX::XMFLOAT3(0.2f, 0.2f, 0.001f));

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
 * @brief 炎パーティクルの発生、移動、回転、および寿命による消滅処理を行います。
 * @param context ゲーム全体の共有データ
 */
void Torch::Update(GameContext& context)
{
    float elapsedTime = float(context.timer.GetElapsedSeconds());

    m_emitTimer += elapsedTime;
    if (m_emitTimer > 0.1f)
    {
        m_emitTimer = 0.0f;
        FlameParticle p;
        p.position = m_position;

        float vx = ((rand() % 100) / 100.0f - 0.5f) * 1.5f;
        float vy = ((rand() % 100) / 100.0f) * 1.0f + 1.0f;
        float vz = ((rand() % 100) / 100.0f - 0.5f) * 1.5f;
        p.velocity = {vx, vy, vz};

        p.angle = ((rand() % 360) * 3.14159f) / 180.0f;
        p.angleSpeed = ((rand() % 100) / 100.0f - 0.5f) * 5.0f;

        p.maxLife = ((rand() % 100) / 100.0f) * 0.5f + 0.3f;
        p.life = p.maxLife;
        p.scale = 1.0f;

        m_particles.push_back(p);
    }

    for (auto it = m_particles.begin(); it != m_particles.end();)
    {
        it->life -= elapsedTime;
        if (it->life <= 0.0f)
        {
            it = m_particles.erase(it);
        }
        else
        {
            it->position.x += it->velocity.x * elapsedTime;
            it->position.y += it->velocity.y * elapsedTime;
            it->position.z += it->velocity.z * elapsedTime;
            it->angle += it->angleSpeed * elapsedTime;

            it->scale = it->life / it->maxLife;
            ++it;
        }
    }
}

/**
 * @brief 松明本体と、ビルボード処理を適用した炎パーティクルを描画します。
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

        if (m_flameShape)
        {
            DirectX::XMVECTOR det;
            DirectX::XMMATRIX invView = DirectX::XMMatrixInverse(&det, view);
            invView.r[3] = DirectX::XMVectorSet(0, 0, 0, 1);

            for (const auto& p : m_particles)
            {
                DirectX::XMMATRIX scaleObj = DirectX::XMMatrixScaling(p.scale, p.scale, p.scale);
                DirectX::XMMATRIX rotZObj = DirectX::XMMatrixRotationZ(p.angle);
                DirectX::XMMATRIX transObj = DirectX::XMMatrixTranslation(p.position.x, p.position.y, p.position.z);

                DirectX::XMMATRIX particleWorld = scaleObj * rotZObj * invView * transObj;

                float red = 1.0f;
                float green = 0.6f * (p.life / p.maxLife);
                float blue = 0.0f;
                m_effect->SetDiffuseColor(DirectX::XMVectorSet(red, green, blue, 1.0f));

                m_effect->SetWorld(particleWorld);
                m_flameShape->Draw(m_effect.get(), m_inputLayout.Get());
            }
        }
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