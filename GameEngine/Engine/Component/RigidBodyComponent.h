#pragma once
#include "IComponent.h"
#include <DirectXMath.h>
#include <SimpleMath.h>

// 物理挙動を持つコンポーネント
class RigidBodyComponent : public IComponent
{
public:
    const char* GetTypeName() const override { return "RigidBody"; }

    bool DrawInspector() override;
    void Update(float dt, GameObject* owner, const ICollisionSource* collisionSource) override;

    void Integrate(float dt)
    {
        if (isKinematic)
            return;
        if (useGravity)
            velocity.y -= 15.0f * gravityScale * dt;
    }

    bool useGravity = true;
    bool isKinematic = false;
    DirectX::SimpleMath::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
    float gravityScale = 1.0f;
    float drag = 5.0f;
};