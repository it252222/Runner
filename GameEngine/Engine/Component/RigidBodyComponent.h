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

    // 物理演算の積分処理を行う
    void Integrate(float dt);

    // 重力の影響を受けるかどうかのフラグ
    bool useGravity = true;

    // 物理演算の影響を受けないかどうかのフラグ
    bool isKinematic = false;

    // 現在の移動速度ベクトル
    DirectX::SimpleMath::Vector3 velocity = {0.0f, 0.0f, 0.0f};

    // 影響を受ける重力の強さの倍率
    float gravityScale = 1.0f;

    // 空気抵抗
    float drag = 5.0f;
};