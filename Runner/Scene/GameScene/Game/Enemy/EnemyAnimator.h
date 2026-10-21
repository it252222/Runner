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

// エネミーのスキルタルアニメーションと視界コーンの描画を管理するクラス
class EnemyAnimator
{
private:
    static constexpr float MODEL_SCALE = 0.3f; // エネミー3Dモデルの拡大縮小スケール

public:
    EnemyAnimator();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context, float sightRange, float sightAngle);
    void Update(float dt, bool forceTPose = false);
    void Render(ID3D11DeviceContext* context, DirectX::CommonStates& states, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj, DirectX::XMFLOAT3 position, float yaw, DirectX::XMFLOAT3 torchPos,
                DirectX::XMFLOAT3 torchColor, float torchRange);

private:
    // 3Dモデルとアニメーションリソース
    std::shared_ptr<DirectX::Model> m_model;           // 敵の3Dモデル
    std::shared_ptr<DX::AnimationSDKMESH> m_animation; // 歩行等のアニメーションデータ

    // スケルトン変換バッファ
    DirectX::ModelBone::TransformArray m_bone;     // 計算済みの最終ボーン変換行列配列
    DirectX::ModelBone::TransformArray m_animBone; // アニメーション適用中のボーン変換行列配列

    // 視界コーンリソース
    std::unique_ptr<DirectX::GeometricPrimitive> m_cone;     // 視界範囲を表す円錐形状
    std::unique_ptr<DirectX::BasicEffect> m_coneEffect;      // コーン描画用の専用エフェクト
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout; // コーン描画用入力レイアウト

    float m_sightRange; // 視界距離
    float m_sightAngle; // 視野角
};