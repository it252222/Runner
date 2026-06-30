#pragma once

#include <memory>
#include <vector>

#include <DirectXMath.h>
#include <Model.h>
#include <Effects.h>
#include <CommonStates.h>
#include <GeometricPrimitive.h>
#include <wrl/client.h>

#include "Animation.h"

class EnemyAnimator
{
private:
    // ==========================================
    // 定数パラメーター（調整用）
    // ==========================================
    static constexpr float MODEL_SCALE = 0.3f; // 3Dモデルの描画スケール

public:
    EnemyAnimator();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context, float sightRange, float sightAngle);

    void Update(float dt, bool forceTPose = false);

    void Render(ID3D11DeviceContext* context, DirectX::CommonStates& states, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj, DirectX::XMFLOAT3 position, float yaw, DirectX::XMFLOAT3 torchPos,
                DirectX::XMFLOAT3 torchColor, float torchRange);

private:
    //----------------------------------------
    // Model & Animation
    //----------------------------------------
    std::unique_ptr<DirectX::Model> m_model;
    std::unique_ptr<DX::AnimationSDKMESH> m_animation;

    // Animation::Apply() が生成するSkinMatrix
    std::vector<DirectX::XMMATRIX> m_skinTransforms;

    //----------------------------------------
    // Search Cone
    //----------------------------------------
    std::unique_ptr<DirectX::GeometricPrimitive> m_cone;
    std::unique_ptr<DirectX::BasicEffect> m_coneEffect;

    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;

    //----------------------------------------
    // Parameters
    //----------------------------------------
    float m_sightRange = 7.0f;
    float m_sightAngle = 90.0f;
};