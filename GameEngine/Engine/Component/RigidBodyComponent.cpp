#include "pch.h"
#include "RigidBodyComponent.h"
#include "ImGui/imgui.h"
#include "GameObject.h"
#include "SphereColliderComponent.h"
#include "../Physics/PhysicsSystem.h"

bool RigidBodyComponent::DrawInspector()
{
    bool changed = false;
    changed |= ImGui::Checkbox("Use Gravity", &useGravity);
    changed |= ImGui::Checkbox("Is Kinematic", &isKinematic);

    ImGui::BeginDisabled(isKinematic);
    changed |= ImGui::DragFloat("Gravity Scale", &gravityScale, 0.05f);
    changed |= ImGui::DragFloat("Drag", &drag, 0.1f, 0.0f, 10.0f);
    changed |= ImGui::DragFloat3("Velocity", &velocity.x, 0.1f);
    ImGui::EndDisabled();

    return changed;
}

void RigidBodyComponent::Update(float dt, GameObject* owner, const ICollisionSource* collisionSource)
{
    if (!owner || isKinematic)
        return;
    // コライダーの取得
    auto* collider = owner->GetComponent<SphereColliderComponent>();
    // 座標をPhysicsSystem向けに変換
    auto p = owner->GetPosition();
    DirectX::XMFLOAT3 pos{ p.x, p.y, p.z };
    // 物理挙動と衝突判定を実行
    PhysicsSystem::ResolveMovement(this, collider, pos, dt, collisionSource);
    // 計算をオブジェクトに適用
    owner->SetPosition(DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z));
}