#include "pch.h"
#include "PlayerAnimator.h"
#include <algorithm>
#include <cmath>

PlayerAnimator::PlayerAnimator()
{
}

/**
 * @brief プレイヤーの3Dモデルと歩行アニメーションデータを読み込んで初期化します。
 */
void PlayerAnimator::Initialize(ID3D11Device* device, ID3D11DeviceContext* /*context*/)
{
    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    m_model =
        DirectX::Model::CreateFromSDKMESH(device, L"Resources/Models/Player_Walk.sdkmesh", fx,
                                          DirectX::ModelLoader_CounterClockwise | DirectX::ModelLoader_IncludeBones);

    if (!m_model)
        return;

    // ボーン配列の初期化とバインドポーズのコピー
    size_t nbones = m_model->bones.size();
    auto animBone = DirectX::ModelBone::MakeArray(nbones);
    m_model->CopyBoneTransformsTo(nbones, animBone.get());

    m_bone = DirectX::ModelBone::MakeArray(nbones);
    m_model->CopyAbsoluteBoneTransforms(nbones, animBone.get(), m_bone.get());

    for (size_t j = 0; j < nbones; ++j)
    {
        m_bone[j] = DirectX::XMMatrixMultiply(m_model->invBindPoseMatrices[j], m_bone[j]);
    }

    // アニメーションファイルのロードとバインド
    m_animation = std::make_unique<DX::AnimationSDKMESH>();
    if (SUCCEEDED(m_animation->Load(L"Resources/Models/Player_Walk.sdkmesh_anim")))
    {
        m_animation->Bind(*m_model);
    }

    // エフェクト側の設定
    m_model->UpdateEffects(
        [&](DirectX::IEffect* effect)
        {
            auto skin = dynamic_cast<DirectX::SkinnedEffect*>(effect);
            if (skin)
            {
                skin->SetPerPixelLighting(true);
            }
        });
}

/**
 * @brief アニメーションの再生時間を進め、ボーンのポーズを更新します。
 */
void PlayerAnimator::Update(float dt, bool forceTPose)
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
 * @brief プレイヤーのスキンドメッシュを描画する
 */
void PlayerAnimator::Render(ID3D11DeviceContext* context, DirectX::CommonStates& states, DirectX::CXMMATRIX view,
                            DirectX::CXMMATRIX proj, DirectX::XMFLOAT3 position, float yaw, DirectX::XMFLOAT3 torchPos,
                            DirectX::XMFLOAT3 torchColor, float torchRange)
{
    if (!m_model)
        return;

    // ワールド変換行列の構築
    DirectX::XMMATRIX world = DirectX::XMMatrixScaling(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE) *
                              DirectX::XMMatrixRotationY(yaw + DirectX::XM_PI) *
                              DirectX::XMMatrixTranslation(position.x, position.y, position.z);

    // 周囲の光源からの影響度を計算
    float attenuation = 0.0f;
    if (torchRange > 0.0f)
    {
        float dx = position.x - torchPos.x;
        float dy = position.y - torchPos.y;
        float dz = position.z - torchPos.z;
        float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq < torchRange * torchRange)
        {
            float dist = std::sqrt(distSq);
            attenuation = (torchRange - dist) / torchRange;
            attenuation = attenuation * attenuation * (3.0f - 2.0f * attenuation);
        }
    }

    float r = std::min(torchColor.x * attenuation + 0.05f, 1.0f);
    float g = std::min(torchColor.y * attenuation + 0.05f, 1.0f);
    float b = std::min(torchColor.z * attenuation + 0.05f, 1.0f);
    DirectX::XMVECTOR diffuseColor = DirectX::XMVectorSet(r, g, b, 1.0f);
    DirectX::XMVECTOR ambientColor = DirectX::XMVectorReplicate(1.0f);
    DirectX::XMVECTOR zeroVec = DirectX::XMVectorZero();

    // メッシュパーツのマテリアルパラメータを更新
    for (const auto& mesh : m_model->meshes)
    {
        for (const auto& part : mesh->meshParts)
        {
            if (auto* skinned = dynamic_cast<DirectX::SkinnedEffect*>(part->effect.get()))
            {
                skinned->SetDiffuseColor(diffuseColor);
                skinned->SetAlpha(1.0f);
                skinned->SetAmbientLightColor(ambientColor);
                skinned->SetEmissiveColor(zeroVec);
                skinned->SetLightDiffuseColor(0, zeroVec);
                skinned->SetLightDiffuseColor(1, zeroVec);
                skinned->SetLightDiffuseColor(2, zeroVec);
            }
            else if (auto* basic = dynamic_cast<DirectX::BasicEffect*>(part->effect.get()))
            {
                basic->SetLightingEnabled(false);
                basic->SetDiffuseColor(diffuseColor);
                basic->SetAlpha(1.0f);
                basic->SetAmbientLightColor(ambientColor);
                basic->SetEmissiveColor(zeroVec);
            }
        }
    }

    // スキニングメッシュの描画実行
    size_t nbones = m_model->bones.size();
    m_model->DrawSkinned(context, states, nbones, m_bone.get(), world, view, proj);
}