#include "pch.h"
#include "PlayerAnimator.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <algorithm>
#include <cmath>

using namespace DirectX;

PlayerAnimator::PlayerAnimator()
{
}

/**
 * @brief プレイヤーの3Dモデルと歩行アニメーションデータを読み込んで初期化します。
 */
void PlayerAnimator::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    auto& rm = ResourceManager::GetInstance();
    m_model = Model::CreateFromSDKMESH(device, L"Resources/Models/Player_Walk.sdkmesh", fx,
                                       ModelLoader_CounterClockwise | ModelLoader_IncludeBones);

    if (!m_model)
        return;

    // ボーン配列の初期化とバインドポーズのコピー
    size_t nbones = m_model->bones.size();
    m_animBone = ModelBone::MakeArray(nbones);
    m_model->CopyBoneTransformsTo(nbones, m_animBone.get());

    m_bone = ModelBone::MakeArray(nbones);
    m_model->CopyAbsoluteBoneTransforms(nbones, m_animBone.get(), m_bone.get());

    for (size_t j = 0; j < nbones; ++j)
    {
        m_bone[j] = XMMatrixMultiply(m_model->invBindPoseMatrices[j], m_bone[j]);
    }

    // アニメーションファイルのロードとバインド
    m_animation = std::make_unique<DX::AnimationSDKMESH>();
    if (SUCCEEDED(m_animation->Load(L"Resources/Models/Player_Walk.sdkmesh_anim")))
    {
        m_animation->Bind(*m_model);
    }

    // エフェクト側の設定
    m_model->UpdateEffects(
        [&](IEffect* effect)
        {
            auto skin = dynamic_cast<SkinnedEffect*>(effect);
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
void PlayerAnimator::Render(ID3D11DeviceContext* context, CommonStates& states, CXMMATRIX view, CXMMATRIX proj,
                            XMFLOAT3 position, float yaw, XMFLOAT3 torchPos, XMFLOAT3 torchColor, float torchRange)
{
    if (!m_model)
        return;

    // ワールド変換行列の構築
    XMMATRIX world = XMMatrixScaling(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE) * XMMatrixRotationY(yaw + XM_PI) *
                     XMMatrixTranslation(position.x, position.y, position.z);

    // 周囲の光源からの影響度を計算
    XMVECTOR lightPos = XMLoadFloat3(&torchPos);
    XMVECTOR playerPos = XMLoadFloat3(&position);
    XMVECTOR lightDir = XMVectorSubtract(playerPos, lightPos);
    float dist = XMVectorGetX(XMVector3Length(lightDir));
    float attenuation = 0.0f;

    if (torchRange > 0.0f && dist < torchRange)
    {
        attenuation = (torchRange - dist) / torchRange;
        attenuation = attenuation * attenuation * (3.0f - 2.0f * attenuation);
    }

    float r = std::min(torchColor.x * attenuation + 0.05f, 1.0f);
    float g = std::min(torchColor.y * attenuation + 0.05f, 1.0f);
    float b = std::min(torchColor.z * attenuation + 0.05f, 1.0f);

    // メッシュパーツのマテリアルパラメータを更新
    for (const auto& mesh : m_model->meshes)
    {
        for (const auto& part : mesh->meshParts)
        {
            auto skinned = dynamic_cast<SkinnedEffect*>(part->effect.get());
            if (skinned)
            {
                skinned->SetDiffuseColor(XMVectorSet(r, g, b, 1));
                skinned->SetAlpha(1.0f);
                skinned->SetAmbientLightColor(XMVectorReplicate(1.0f));
                skinned->SetEmissiveColor(XMVectorZero());
                skinned->SetLightDiffuseColor(0, XMVectorZero());
                skinned->SetLightDiffuseColor(1, XMVectorZero());
                skinned->SetLightDiffuseColor(2, XMVectorZero());
            }
            else
            {
                auto basic = dynamic_cast<BasicEffect*>(part->effect.get());
                if (basic)
                {
                    basic->SetLightingEnabled(false);
                    basic->SetDiffuseColor(XMVectorSet(r, g, b, 1.0f));
                    basic->SetAlpha(1.0f);
                    basic->SetAmbientLightColor(XMVectorReplicate(1.0f));
                    basic->SetEmissiveColor(XMVectorZero());
                }
            }
        }
    }

    // スキニングメッシュの描画実行
    size_t nbones = m_model->bones.size();
    m_model->DrawSkinned(context, states, nbones, m_bone.get(), world, view, proj);
}