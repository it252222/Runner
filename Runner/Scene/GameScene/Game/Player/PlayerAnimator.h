#pragma once

#include <memory>
#include <vector>

#include <DirectXMath.h>
#include <Model.h>
#include <Effects.h>
#include <CommonStates.h>
#include <wrl/client.h>

#include "Animation.h"

class PlayerAnimator
{
private:
    // ★スケールを 0.01f に戻しています
    static constexpr float MODEL_SCALE = 0.01f;

public:
    PlayerAnimator();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);

    void Update(float dt, bool forceTPose = false);

    void Render(ID3D11DeviceContext* context, DirectX::CommonStates& states, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj, DirectX::XMFLOAT3 position, float yaw, DirectX::XMFLOAT3 torchPos,
                DirectX::XMFLOAT3 torchColor, float torchRange);

private:
    std::shared_ptr<DirectX::Model> m_model;
    std::shared_ptr<DX::AnimationSDKMESH> m_animation;

    // ★EnemyAnimatorと完全に同じバッファ構成に戻しました
    DirectX::ModelBone::TransformArray m_bone;
    DirectX::ModelBone::TransformArray m_animBone;
};