#pragma once
#include <memory>
#include "Model.h"
#include "Animation.h"

class SdkmeshTest
{
public:
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Update(float dt);
    void Render(ID3D11DeviceContext* context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

private:
    // モデル
    std::unique_ptr<DirectX::Model> m_model;

    // SDKアニメーション
    std::unique_ptr<DX::AnimationSDKMESH> m_animation;

    // スケルトン (ブログの mpBone に該当)
    DirectX::ModelBone::TransformArray m_bone;

    // アニメーションスケルトン (ブログの mpAnimBone に該当)
    DirectX::ModelBone::TransformArray m_animBone;
};