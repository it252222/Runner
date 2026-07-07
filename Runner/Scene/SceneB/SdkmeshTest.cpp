#include "pch.h" // 新規プロジェクトの環境に合わせて適宜変更してください
#include "SdkmeshTest.h"

using namespace DirectX;

void SdkmeshTest::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    // 1. モデルとアニメーションの読み込み
    EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");
    m_model = Model::CreateFromSDKMESH(device, L"Resources/Models/Walking.sdkmesh", fx,
                                       ModelLoader_CounterClockwise | ModelLoader_IncludeBones);

    if (m_model)
    {
        m_animation = std::make_unique<DX::AnimationSDKMESH>();
        m_animation->Load(L"Resources/Models/Walking.sdkmesh_anim");
        m_animation->Bind(*m_model);

        m_localBones.resize(m_model->bones.size(), XMMatrixIdentity());
        m_absoluteBones.resize(m_model->bones.size(), XMMatrixIdentity());
        m_skinBones.resize(m_model->bones.size(), XMMatrixIdentity());
    }

    // 2. 骨格デバッグ描画用の初期化
    m_states = std::make_unique<CommonStates>(device);
    m_batch = std::make_unique<PrimitiveBatch<VertexPositionColor>>(context);
    m_debugEffect = std::make_unique<BasicEffect>(device);
    m_debugEffect->SetVertexColorEnabled(true);

    const void* shaderByteCode;
    size_t byteCodeLength;
    m_debugEffect->GetVertexShaderBytecode(&shaderByteCode, &byteCodeLength);
    device->CreateInputLayout(VertexPositionColor::InputElements, VertexPositionColor::InputElementCount,
                              shaderByteCode, byteCodeLength, m_debugInputLayout.GetAddressOf());
}

void SdkmeshTest::Update(float dt)
{
    if (!m_model || !m_animation)
        return;

    m_animation->Update(dt);

    // =========================================================
    // 1. ベースのローカル行列（Tポーズ）をコピー
    // =========================================================
    std::vector<DirectX::XMMATRIX> animBones(m_model->bones.size());
    for (size_t i = 0; i < m_model->bones.size(); ++i)
    {
        animBones[i] = m_model->boneMatrices[i];
    }

    // =========================================================
    // 2. アニメーションを適用（animBones の中身が上書きされます）
    // =========================================================
    m_animation->Apply(*m_model, animBones.size(), animBones.data());

    // =========================================================
    // 3. 親の動きを子に伝える（絶対行列化）
    // =========================================================
    // ※手動で作っていた m_localBones は不要になります。animBones を直接渡します。
    m_model->CopyAbsoluteBoneTransforms(m_model->bones.size(), animBones.data(), m_absoluteBones.data());

    // =========================================================
    // 4. Tポーズを打ち消して最終的なスキン行列を作る
    // =========================================================
    for (size_t i = 0; i < m_model->bones.size(); ++i)
    {
        m_skinBones[i] = DirectX::XMMatrixMultiply(m_model->invBindPoseMatrices[i], m_absoluteBones[i]);
    }
}

void SdkmeshTest::Render(ID3D11DeviceContext* context, CXMMATRIX view, CXMMATRIX proj)
{
    if (!m_model)
        return;

    // テスト用に原点に少し小さく表示します
    XMMATRIX world = XMMatrixScaling(0.001f, 0.001f, 0.001f) * XMMatrixTranslation(0.0f, 0.0f, 0.0f);

    // ==========================================
    // 1. 肉体（モデル）の描画
    // ==========================================
    for (const auto& mesh : m_model->meshes)
    {
        mesh->PrepareForRendering(context, *m_states);
        for (const auto& part : mesh->meshParts)
        {
            auto skinned = dynamic_cast<SkinnedEffect*>(part->effect.get());
            if (skinned)
            {
                skinned->SetBoneTransforms(m_skinBones.data(), m_skinBones.size());
            }
        }
        mesh->Draw(context, world, view, proj);
    }

    // ==========================================
    // 2. 骨格（スケルトン）のデバッグ描画
    // ==========================================
    // モデルに埋もれないよう、深度テストをオフにして最前面に線を描画します
    context->OMSetBlendState(m_states->Opaque(), nullptr, 0xFFFFFFFF);
    context->OMSetDepthStencilState(m_states->DepthNone(), 0);
    context->RSSetState(m_states->CullNone());

    m_debugEffect->SetWorld(world);
    m_debugEffect->SetView(view);
    m_debugEffect->SetProjection(proj);
    m_debugEffect->Apply(context);
    context->IASetInputLayout(m_debugInputLayout.Get());

    m_batch->Begin();

    for (size_t i = 0; i < m_model->bones.size(); ++i)
    {
        uint32_t parentIndex = m_model->bones[i].parentIndex;

        // 親の骨が存在する場合、親から子へ線を引く
        if (parentIndex != ModelBone::c_Invalid)
        {
            // 絶対行列の4行目（r[3]）には、その関節のワールド座標（X, Y, Z）が入っています
            XMVECTOR childPos = m_absoluteBones[i].r[3];
            XMVECTOR parentPos = m_absoluteBones[parentIndex].r[3];

            // 親が赤、子が黄色のグラデーションの線を描画
            VertexPositionColor vParent(parentPos, Colors::Red);
            VertexPositionColor vChild(childPos, Colors::Yellow);

            m_batch->DrawLine(vParent, vChild);
        }
    }

    m_batch->End();

    // 描画ステートを元に戻す
    context->OMSetDepthStencilState(m_states->DepthDefault(), 0);
}