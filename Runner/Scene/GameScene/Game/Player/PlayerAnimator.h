#pragma once
#include <memory>
#include <vector>
#include <DirectXMath.h>
#include <Model.h>
#include <Effects.h>
#include <CommonStates.h>
#include <wrl/client.h>
#include "Animation.h"

// 3人称視点時のプレイヤーのスケルタルアニメーションと描画を管理するクラス
class PlayerAnimator
{
private:
    static constexpr float MODEL_SCALE = 0.01f; // モデルの拡大縮小スケール

public:
    PlayerAnimator();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Update(float dt, bool forceTPose = false);
    void Render(ID3D11DeviceContext* context, DirectX::CommonStates& states, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj, DirectX::XMFLOAT3 position, float yaw, DirectX::XMFLOAT3 torchPos,
                DirectX::XMFLOAT3 torchColor, float torchRange);

private:
    // 3Dモデルとアニメーション管理リソース
    std::shared_ptr<DirectX::Model> m_model;           // プレイヤーの3Dモデル
    std::shared_ptr<DX::AnimationSDKMESH> m_animation; // 歩行などのアニメーションデータ

    // ボーン変換配列
    DirectX::ModelBone::TransformArray m_bone;     // 計算済みの最終ボーン変換行列配列
    DirectX::ModelBone::TransformArray m_animBone; // アニメーション適用中のボーン変換行列配列
};