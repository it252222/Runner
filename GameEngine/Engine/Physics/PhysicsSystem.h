#pragma once
#include "ICollisionSource.h"
#include "../Component/SphereColliderComponent.h"
#include "../Component/RigidBodyComponent.h"
#include <DirectXMath.h>

class PhysicsSystem
{
public:
    static void ResolveMovement(RigidBodyComponent* rigidBody, SphereColliderComponent* collider,
        DirectX::XMFLOAT3& position, float dt, const ICollisionSource* collisionSource,
        bool* outIsGrounded = nullptr)
    {
        if (outIsGrounded)
            *outIsGrounded = false;

        if (!rigidBody || rigidBody->isKinematic)
            return;

        bool hasCollider = collider && collider->enabled && collisionSource;

        // 重力を速度に積分
        rigidBody->Integrate(dt);

        // X軸移動
        position.x += rigidBody->velocity.x * dt;
        if (hasCollider)
        {
            auto sphereX = collider->GetWorldSphere(position);
            if (collisionSource->CheckWallCollision(sphereX))
            {
                position.x -= rigidBody->velocity.x * dt;
                rigidBody->velocity.x = 0.0f;
            }
        }

        // Z軸移動
        position.z += rigidBody->velocity.z * dt;
        if (hasCollider)
        {
            auto sphereZ = collider->GetWorldSphere(position);
            if (collisionSource->CheckWallCollision(sphereZ))
            {
                position.z -= rigidBody->velocity.z * dt;
                rigidBody->velocity.z = 0.0f;
            }
        }

        // Y軸移動
        position.y += rigidBody->velocity.y * dt;
        if (hasCollider)
        {
            auto sphereY = collider->GetWorldSphere(position);
            float groundY = 0.0f;

            if (collisionSource->CheckFloorCollision(sphereY, groundY))
            {
                if (position.y < groundY)
                {
                    position.y = groundY;
                    rigidBody->velocity.y = 0.0f;

                    // 接地中は摩擦で横方向の速度を減衰させる
                    rigidBody->velocity.x *= (1.0f - rigidBody->drag * dt);
                    rigidBody->velocity.z *= (1.0f - rigidBody->drag * dt);

                    if (outIsGrounded)
                        *outIsGrounded = true;
                }
            }
        }
    }
};