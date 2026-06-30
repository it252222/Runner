#include "pch.h"
#include "EnemyAnimator.h"

#include <algorithm>
#include <cmath>

using namespace DirectX;

EnemyAnimator::EnemyAnimator() : m_sightRange(7.0f), m_sightAngle(90.0f)
{
}

void EnemyAnimator::Initialize(ID3D11Device* device, ID3D11DeviceContext* context, float sightRange, float sightAngle)
{
    m_sightRange = sightRange;
    m_sightAngle = sightAngle;

    //------------------------------------------------
    // Model
    //------------------------------------------------

    EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    m_model = Model::CreateFromSDKMESH(device, L"Resources/Models/Walking.sdkmesh", fx,
                                       ModelLoader_CounterClockwise | ModelLoader_IncludeBones);

    if (!m_model)
        return;

    //------------------------------------------------
    // Animation
    //------------------------------------------------

    m_animation = std::make_unique<DX::AnimationSDKMESH>();

    if (FAILED(m_animation->Load(L"Resources/Models/Walking.sdkmesh_anim")))
    {
        m_animation.reset();
        return;
    }

    if (!m_animation->Bind(*m_model))
    {
        m_animation.reset();
        return;
    }



    //------------------------------------------------
    // Skin Matrix Buffer
    //------------------------------------------------

    m_skinTransforms.resize(m_model->bones.size());

    //------------------------------------------------
    // Search Cone
    //------------------------------------------------

    float diameter = m_sightRange * 2.0f * tanf(XMConvertToRadians(m_sightAngle * 0.5f));

    m_cone = GeometricPrimitive::CreateCone(context, diameter, m_sightRange, 32);

    m_coneEffect = std::make_unique<BasicEffect>(device);

    m_coneEffect->SetLightingEnabled(false);

    m_coneEffect->SetDiffuseColor(XMVectorSet(1.0f, 0.0f, 0.0f, 1.0f));

    m_coneEffect->SetAlpha(0.30f);

    const void* shaderCode = nullptr;
    size_t shaderLength = 0;

    m_coneEffect->GetVertexShaderBytecode(&shaderCode, &shaderLength);

    device->CreateInputLayout(GeometricPrimitive::VertexType::InputElements,
                              GeometricPrimitive::VertexType::InputElementCount, shaderCode, shaderLength,
                              m_inputLayout.ReleaseAndGetAddressOf());
}

void EnemyAnimator::Update(float dt)
{
    if (!m_animation || !m_model)
        return;

    // アニメーション時間を進める
    m_animation->Update(dt);

    // Animation.cpp が
    // invBindPose × AbsoluteBone
    // まで計算してくれる
    m_animation->Apply(*m_model, m_skinTransforms.size(), m_skinTransforms.data());
}
void EnemyAnimator::Render(ID3D11DeviceContext* context, CommonStates& states, CXMMATRIX view, CXMMATRIX proj,
                           XMFLOAT3 position, float yaw, XMFLOAT3 torchPos, XMFLOAT3 torchColor, float torchRange)
{
    if (!m_model)
        return;

    XMMATRIX world = XMMatrixScaling(0.3f, 0.3f, 0.3f) * XMMatrixRotationY(yaw + XM_PI) *
                     XMMatrixTranslation(position.x, position.y, position.z);

    //----------------------------------------
    // Torch Light
    //----------------------------------------

    XMVECTOR lightPos = XMLoadFloat3(&torchPos);
    XMVECTOR enemyPos = XMLoadFloat3(&position);

    XMVECTOR lightDir = XMVectorSubtract(enemyPos, lightPos);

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

    //----------------------------------------
    // Draw Mesh
    //----------------------------------------

    for (const auto& mesh : m_model->meshes)
    {
        mesh->PrepareForRendering(context, states);

        for (const auto& part : mesh->meshParts)
        {
            auto skinned = dynamic_cast<SkinnedEffect*>(part->effect.get());

            if (skinned)
            {
                skinned->SetBoneTransforms(m_skinTransforms.data(), m_skinTransforms.size());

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

        mesh->Draw(context, world, view, proj);
    }

    //----------------------------------------
    // Search Cone
    //----------------------------------------

    if (m_cone)
    {
        m_coneEffect->SetView(view);
        m_coneEffect->SetProjection(proj);

        float offset = m_sightRange * 0.5f;

        XMMATRIX coneWorld = XMMatrixTranslation(0.0f, -offset, 0.0f) * XMMatrixRotationX(-XM_PIDIV2) *
                             XMMatrixRotationY(yaw) * XMMatrixTranslation(position.x, position.y + 0.5f, position.z);

        m_coneEffect->SetWorld(coneWorld);

        context->OMSetBlendState(states.AlphaBlend(), nullptr, 0xffffffff);

        context->RSSetState(states.CullNone());

        m_cone->Draw(m_coneEffect.get(), m_inputLayout.Get(), true, false);

        context->OMSetBlendState(nullptr, nullptr, 0xffffffff);

        context->RSSetState(nullptr);
    }
}