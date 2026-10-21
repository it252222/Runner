#pragma once
#include "IComponent.h"
#include <DirectXMath.h>
#include <SimpleMath.h>

// 物理挙動を持つコンポーネントクラス
class RigidBodyComponent : public IComponent
{
public:
    // インスペクタに表示するコンポーネントの型名を取得する
    const char* GetTypeName() const override
    {
        return "RigidBody";
    }

    // インスペクタでのUI描画処理
    bool DrawInspector() override;

    // 毎フレームの更新処理
    void Update(float /*dt*/, GameObject* /*owner*/, const ICollisionSource* /*collisionSource*/) override;

    /*
     * @brief 経過時間に基づいて重力などの加速度を速度に加算する
     *
     * @param dt デルタタイム
     *
     * @return なし
     */
    void Integrate(float dt)
    {
        // キネマティックの場合は何もしない
        if (isKinematic)
            return;

        // 重力が有効な場合、Y軸下方向へ重力加速度を加算する
        if (useGravity)
        {
            // 重力定数にスケールと経過時間を掛けて速度を落とす
            velocity.y -= 15.0f * gravityScale * dt;
        }
    }

    // 重力の影響を受けるかどうかのフラグ
    bool useGravity = true;

    // 物理演算の影響を受けないかどうかのフラグ
    bool isKinematic = false;

    // 現在の移動速度ベクトル
    DirectX::SimpleMath::Vector3 velocity = {0.0f, 0.0f, 0.0f};

    // 影響を受ける重力の強さの倍率
    float gravityScale = 1.0f;

    // 空気抵抗（移動に対する減衰係数）
    float drag = 5.0f;
};