#include "pch.h"
#include "SdkmeshTest.h"

using namespace DirectX;

void SdkmeshTest::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    // ==========================================
    // モデルとアニメーションの読み込み（サイト準拠）
    // ==========================================
    m_model = Model::CreateFromSDKMESH(device, L"Resources/Models/Walking.sdkmesh", fx,
                                       ModelLoader_CounterClockwise | ModelLoader_IncludeBones);

    if (m_model)
    {
        size_t nbones = m_model->bones.size();

        m_animBone = ModelBone::MakeArray(nbones);
        m_model->CopyBoneTransformsTo(nbones, m_animBone.get());

        m_bone = ModelBone::MakeArray(nbones);
        m_model->CopyAbsoluteBoneTransforms(nbones, m_animBone.get(), m_bone.get());

        for (size_t j = 0; j < nbones; ++j)
        {
            m_bone[j] = XMMatrixMultiply(m_model->invBindPoseMatrices[j], m_bone[j]);
        }

        m_animation = std::make_unique<DX::AnimationSDKMESH>();
        m_animation->Load(L"Resources/Models/Walking.sdkmesh_anim"); // 対象のanimに変更
        m_animation->Bind(*m_model);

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
}

void SdkmeshTest::Update(float dt)
{
    if (!m_model || !m_animation)
        return;

    // ==========================================
    // アニメーションの再生（サイト準拠）
    // ==========================================
    // サイトでは 0.02f 固定でしたが、実際の時間(dt)を入れます
    m_animation->Update(dt);

    size_t nbones = m_model->bones.size();

    // ブログの通りの記述：m_bone(スキン行列)に対して直接Applyする
    m_animation->Apply(*m_model, nbones, m_bone.get());
}

void SdkmeshTest::Render(ID3D11DeviceContext* context, CXMMATRIX view, CXMMATRIX proj)
{
    if (!m_model)
        return;

    // 描画位置の調整（必要に応じてX軸回転を入れてください）
    XMMATRIX rotation = XMMatrixRotationX(-XM_PIDIV2);
    XMMATRIX world = XMMatrixScaling(0.01f, 0.01f, 0.01f) * rotation * XMMatrixTranslation(0.0f, 0.0f, 0.0f);

    Microsoft::WRL::ComPtr<ID3D11Device> device;
    context->GetDevice(device.GetAddressOf());
    DirectX::CommonStates states(device.Get());
    // ==========================================
    // モデルの描画（サイト準拠）
    // ==========================================
    size_t nbones = m_model->bones.size();

    m_model->DrawSkinned(context, states, nbones, m_bone.get(), world, view, proj);
}