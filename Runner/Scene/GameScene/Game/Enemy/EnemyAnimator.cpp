#include "pch.h"
#include "EnemyAnimator.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <algorithm>
#include <cmath>

EnemyAnimator::EnemyAnimator() : m_sightRange(7.0f), m_sightAngle(90.0f)
{
}

/**
 * @brief 敵の3Dモデル、歩行アニメーション、および視界範囲を示すコーン形状を初期化します。
 */
void EnemyAnimator::Initialize(ID3D11Device* device, ID3D11DeviceContext* context, float sightRange, float sightAngle)
{
    m_sightRange = sightRange;
    m_sightAngle = sightAngle;

    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    // リソースマネージャーまたはモデルローダーから歩行モデルを読み込み
    auto& rm = ResourceManager::GetInstance();
    m_model = DirectX::Model::CreateFromSDKMESH(device, L"Resources/Models/Walking.sdkmesh", fx,
                                       DirectX::ModelLoader_CounterClockwise | DirectX::ModelLoader_IncludeBones);

    if (!m_model)
        return;

    // ボーン配列の初期化とバインドポーズのコピー
    size_t nbones = m_model->bones.size();
    m_animBone = DirectX::ModelBone::MakeArray(nbones);
    m_model->CopyBoneTransformsTo(nbones, m_animBone.get());

    m_bone = DirectX::ModelBone::MakeArray(nbones);
    m_model->CopyAbsoluteBoneTransforms(nbones, m_animBone.get(), m_bone.get());

    for (size_t j = 0; j < nbones; ++j)
    {
        m_bone[j] = XMMatrixMultiply(m_model->invBindPoseMatrices[j], m_bone[j]);
    }

    // アニメーションファイルのロードとバインド
    m_animation = std::make_unique<DX::AnimationSDKMESH>();
    if (SUCCEEDED(m_animation->Load(L"Resources/Models/Walking.sdkmesh_anim")))
    {
        m_animation->Bind(*m_model);
    }

    // エフェクト設定
    m_model->UpdateEffects(
        [&](DirectX::IEffect* effect)
        {
            auto skin = dynamic_cast<DirectX::SkinnedEffect*>(effect);
            if (skin)
            {
                skin->SetPerPixelLighting(true);
            }
        });

    // 視界範囲を可視化するためのコーンのプリミティブを生成
    float halfAngle = DirectX::XMConvertToRadians(m_sightAngle * 0.5f);
    float correctedHeight = m_sightRange * cosf(halfAngle);   // 実際のコーンの高さ
    float diameter = (m_sightRange * sinf(halfAngle)) * 2.0f; // 実際のコーンの底面の直径

    m_cone = DirectX::GeometricPrimitive::CreateCone(context, diameter, correctedHeight, 32);

    m_coneEffect = std::make_unique<DirectX::BasicEffect>(device);
    m_coneEffect->SetLightingEnabled(false);
    m_coneEffect->SetDiffuseColor(DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 1.0f)); // 半透明の赤色
    m_coneEffect->SetAlpha(0.30f);

    const void* shaderCode = nullptr;
    size_t shaderLength = 0;
    m_coneEffect->GetVertexShaderBytecode(&shaderCode, &shaderLength);
    device->CreateInputLayout(DirectX::GeometricPrimitive::VertexType::InputElements,
                              DirectX::GeometricPrimitive::VertexType::InputElementCount, shaderCode, shaderLength,
                              m_inputLayout.ReleaseAndGetAddressOf());
}

/**
 * @brief アニメーションの再生時間を進め、ボーンのポーズを更新します。
 */
void EnemyAnimator::Update(float dt, bool forceTPose)
{
    if (!m_model || !m_animation)
        return;

    if (!forceTPose)
    {
        m_animation->Update(dt);
    }

    size_t nbones = m_model->bones.size();
    m_animation->Apply(*m_model, nbones, m_bone.get());
}

/**
 * @brief 敵のスキンドメッシュモデルと、視界を表す赤いコーンを描画します。
 */
void EnemyAnimator::Render(GameContext& gameContext, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, DirectX::XMFLOAT3 position, float yaw,
                           DirectX::XMFLOAT3 torchPos, DirectX::XMFLOAT3 torchColor, float torchRange)
{
    if (!m_model)
        return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    auto& states = gameContext.commonStates;

    // ワールド変換行列の構築
    DirectX::XMMATRIX world = DirectX::XMMatrixScaling(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE) * DirectX::XMMatrixRotationY(yaw + DirectX::XM_PI) *
                     DirectX::XMMatrixTranslation(position.x, position.y, position.z);

    // 周囲の光源からの影響度を計算
    DirectX::XMVECTOR lightPos = DirectX::XMLoadFloat3(&torchPos);
    DirectX::XMVECTOR enemyPos = DirectX::XMLoadFloat3(&position);
    DirectX::XMVECTOR lightDir = DirectX::XMVectorSubtract(enemyPos, lightPos);
    float dist = DirectX::XMVectorGetX(DirectX::XMVector3Length(lightDir));
    float attenuation = 0.0f;

    if (torchRange > 0.0f && dist < torchRange)
    {
        attenuation = (torchRange - dist) / torchRange;
        attenuation = attenuation * attenuation * (3.0f - 2.0f * attenuation);
    }

    float r = std::min(torchColor.x * attenuation + 0.05f, 1.0f);
    float g = std::min(torchColor.y * attenuation + 0.05f, 1.0f);
    float b = std::min(torchColor.z * attenuation + 0.05f, 1.0f);

    // 各メッシュパーツのマテリアルパラメータを更新
    for (const auto& mesh : m_model->meshes)
    {
        for (const auto& part : mesh->meshParts)
        {
            if (auto* fog = dynamic_cast<DirectX::IEffectFog*>(part->effect.get()))
            {
                fog->SetFogEnabled(gameContext.fogEnabled);
                fog->SetFogColor(gameContext.fogColor);
                fog->SetFogStart(gameContext.fogStart);
                fog->SetFogEnd(gameContext.fogEnd);
            }

            auto skinned = dynamic_cast<DirectX::SkinnedEffect*>(part->effect.get());
            if (skinned)
            {
                skinned->SetDiffuseColor(DirectX::XMVectorSet(r, g, b, 1));
                skinned->SetAlpha(1.0f);
                skinned->SetAmbientLightColor(DirectX::XMVectorReplicate(1.0f));
                skinned->SetEmissiveColor(DirectX::XMVectorZero());
                skinned->SetLightDiffuseColor(0, DirectX::XMVectorZero());
                skinned->SetLightDiffuseColor(1, DirectX::XMVectorZero());
                skinned->SetLightDiffuseColor(2, DirectX::XMVectorZero());
            }
            else
            {
                auto basic = dynamic_cast<DirectX::BasicEffect*>(part->effect.get());
                if (basic)
                {
                    basic->SetLightingEnabled(false);
                    basic->SetDiffuseColor(DirectX::XMVectorSet(r, g, b, 1.0f));
                    basic->SetAlpha(1.0f);
                    basic->SetAmbientLightColor(DirectX::XMVectorReplicate(1.0f));
                    basic->SetEmissiveColor(DirectX::XMVectorZero());
                }
            }
        }
    }

    // スキニングメッシュの描画実行
    size_t nbones = m_model->bones.size();
    m_model->DrawSkinned(context, states, nbones, m_bone.get(), world, view, proj);

    // 視界範囲コーンの描画
    if (m_cone)
    {
        m_coneEffect->SetView(view);
        m_coneEffect->SetProjection(proj);
        m_coneEffect->SetFogEnabled(gameContext.fogEnabled);
        m_coneEffect->SetFogColor(gameContext.fogColor);
        m_coneEffect->SetFogStart(gameContext.fogStart);
        m_coneEffect->SetFogEnd(gameContext.fogEnd);

        float halfAngle = DirectX::XMConvertToRadians(m_sightAngle * 0.5f);
        float correctedHeight = m_sightRange * cosf(halfAngle);
        float offset = correctedHeight * 0.5f;

        DirectX::XMMATRIX coneWorld = DirectX::XMMatrixScaling(1.0f, 1.0f, 0.01f) * DirectX::XMMatrixTranslation(0.0f, -offset, 0.0f) *
                                      DirectX::XMMatrixRotationX(-DirectX::XM_PIDIV2) * DirectX::XMMatrixRotationY(yaw) *
                                      DirectX::XMMatrixTranslation(position.x, position.y + 0.5f, position.z);

        m_coneEffect->SetWorld(coneWorld);

        context->OMSetBlendState(states.AlphaBlend(), nullptr, 0xffffffff);
        context->RSSetState(states.CullNone());

        m_cone->Draw(m_coneEffect.get(), m_inputLayout.Get(), true, false);

        context->OMSetBlendState(nullptr, nullptr, 0xffffffff);
        context->RSSetState(nullptr);
    }
}