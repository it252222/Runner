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

// 敵の3Dモデルアニメーションと視界コーンの描画管理クラス
class EnemyAnimator
{
private:
    static constexpr float MODEL_SCALE = 0.3f; // 3Dモデルの描画スケール

public:
    EnemyAnimator();

    // 初期化（モデル読込、視界パラメータ設定など）
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context, float sightRange, float sightAngle);

    // アニメーションの更新
    void Update(float dt, bool forceTPose = false);

    // スキニングモデルと視界コーンの描画
    void Render(ID3D11DeviceContext* context, DirectX::CommonStates& states, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj, DirectX::XMFLOAT3 position, float yaw, DirectX::XMFLOAT3 torchPos,
                DirectX::XMFLOAT3 torchColor, float torchRange);

private:
    std::shared_ptr<DirectX::Model> m_model;
    std::shared_ptr<DX::AnimationSDKMESH> m_animation;

    // 計算用行列バッファ群（各敵ごとに固有なのでこれは共有しない）
    DirectX::ModelBone::TransformArray m_bone;
    DirectX::ModelBone::TransformArray m_animBone;

    std::unique_ptr<DirectX::GeometricPrimitive> m_cone;     // コーンの形状データ
    std::unique_ptr<DirectX::BasicEffect> m_coneEffect;      // コーン描画用エフェクト
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout; // 頂点レイアウト

    float m_sightRange; // 視界距離
    float m_sightAngle; // 視野角
};