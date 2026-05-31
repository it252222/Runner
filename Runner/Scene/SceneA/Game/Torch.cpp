// Torch.cpp
#include "pch.h"
#include "Torch.h"
#include <cstdlib> // rand()用

Torch::Torch() : m_position(0.0f, 0.0f, 2.0f), m_color(1.0f, 0.6f, 0.2f), m_range(10.0f)
{
}

void Torch::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // 松明本体の球体モデル
    m_shape = DirectX::GeometricPrimitive::CreateSphere(deviceContext, 0.2f);

    // 炎用の平面モデル（DirectXTKにはCreatePlaneがない場合があるため、非常に薄いBoxで代用）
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

void Torch::Update(GameContext& context)
{
    float dt = float(context.timer.GetElapsedSeconds());
    float speed = 2.0f * dt;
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

    // --- 炎パーティクルの発生 ---
    m_emitTimer += dt;
    if (m_emitTimer > 0.03f) // 0.03秒ごとに発生
    {
        m_emitTimer = 0.0f;
        FlameParticle p;
        p.position = m_position; // 松明の中心から発生

        // 上方向をベースに、XとZに少しランダムな速度を加えて散らす
        float vx = ((rand() % 100) / 100.0f - 0.5f) * 1.5f;
        float vy = ((rand() % 100) / 100.0f) * 2.0f + 1.0f; // 必ず上へ
        float vz = ((rand() % 100) / 100.0f - 0.5f) * 1.5f;
        p.velocity = {vx, vy, vz};

        p.angle = ((rand() % 360) * 3.14159f) / 180.0f;         // ランダムな初期角度
        p.angleSpeed = ((rand() % 100) / 100.0f - 0.5f) * 5.0f; // 回転速度

        p.maxLife = ((rand() % 100) / 100.0f) * 0.5f + 0.3f; // 寿命
        p.life = p.maxLife;
        p.scale = 1.0f;

        m_particles.push_back(p);
    }

    // --- 炎パーティクルの更新と消滅 ---
    for (auto it = m_particles.begin(); it != m_particles.end();)
    {
        it->life -= dt;
        if (it->life <= 0.0f)
        {
            // 寿命が尽きたら削除
            it = m_particles.erase(it);
        }
        else
        {
            // 移動と回転
            it->position.x += it->velocity.x * dt;
            it->position.y += it->velocity.y * dt;
            it->position.z += it->velocity.z * dt;
            it->angle += it->angleSpeed * dt;

            // 寿命が減るにつれてスケールを小さくし、フェードアウト感を出す
            it->scale = it->life / it->maxLife;
            ++it;
        }
    }
}

void Torch::DrawDebug(DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    if (m_shape && m_effect)
    {
        // 1. 松明本体（球体）の描画
        DirectX::XMMATRIX world = DirectX::XMMatrixTranslation(m_position.x, m_position.y, m_position.z);
        m_effect->SetDiffuseColor(DirectX::XMVectorSet(m_color.x, m_color.y, m_color.z, 1.0f));
        m_effect->SetWorld(world);
        m_effect->SetView(view);
        m_effect->SetProjection(proj);
        m_shape->Draw(m_effect.get(), m_inputLayout.Get());

        // 2. 炎パーティクルの描画
        if (m_flameShape)
        {
            // ビルボード処理：カメラ（View）の逆行列を計算し、回転成分だけ抽出する
            DirectX::XMVECTOR det;
            DirectX::XMMATRIX invView = DirectX::XMMatrixInverse(&det, view);
            invView.r[3] = DirectX::XMVectorSet(0, 0, 0, 1); // 平行移動成分をリセット

            for (const auto& p : m_particles)
            {
                // パーティクル用の変換行列を作成
                DirectX::XMMATRIX scaleObj = DirectX::XMMatrixScaling(p.scale, p.scale, p.scale);
                DirectX::XMMATRIX rotZObj = DirectX::XMMatrixRotationZ(p.angle); // クルクル回す
                DirectX::XMMATRIX transObj = DirectX::XMMatrixTranslation(p.position.x, p.position.y, p.position.z);

                // 行列の合成順序: スケール -> 自身の回転 -> カメラへ向く回転(ビルボード) -> 移動
                DirectX::XMMATRIX particleWorld = scaleObj * rotZObj * invView * transObj;

                // 炎の色：寿命に応じてオレンジから赤っぽく変化させる
                float red = 1.0f;
                float green = 0.6f * (p.life / p.maxLife); // だんだん緑成分が減って赤くなる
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