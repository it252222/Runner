#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <DirectXCollision.h>
#include <DirectXMath.h>
#include <nlohmann/json.hpp>

class BoxColliderComponent : public IComponent
{
public:
    const char* GetTypeName() const override { return "Box Collider"; }

    bool enabled = true;
    bool moveWithDoor = true;
    DirectX::XMFLOAT3 offset = { 0.0f, 0.0f, 0.0f };
    DirectX::XMFLOAT3 extents = { 1.0f, 1.0f, 1.0f };

    bool DrawInspector() override;

    // AABB版（回転しない単純な判定用・後方互換）
    DirectX::BoundingBox GetWorldBox(const DirectX::XMFLOAT3& ownerPos) const
    {
        DirectX::BoundingBox box;
        box.Center = DirectX::XMFLOAT3(ownerPos.x + offset.x, ownerPos.y + offset.y, ownerPos.z + offset.z);
        box.Extents = extents;
        return box;
    }

    DirectX::BoundingOrientedBox GetWorldOBB(const DirectX::XMFLOAT3& ownerPos, const DirectX::XMFLOAT3& ownerRot) const
    {
        DirectX::BoundingOrientedBox obb;

        // オブジェクトの回転からクォータニオンを生成
        DirectX::XMVECTOR quat = DirectX::XMQuaternionRotationRollPitchYaw(ownerRot.x, ownerRot.y, ownerRot.z);
        DirectX::XMStoreFloat4(&obb.Orientation, quat);

        DirectX::XMVECTOR localOffset = DirectX::XMLoadFloat3(&offset);
        DirectX::XMVECTOR rotOffset = DirectX::XMVector3Rotate(localOffset, quat);
        DirectX::XMVECTOR worldCenter = DirectX::XMVectorAdd(DirectX::XMLoadFloat3(&ownerPos), rotOffset);

        DirectX::XMStoreFloat3(&obb.Center, worldCenter);
        obb.Extents = extents;

        return obb;
    }

    nlohmann::json SaveToJson() const override;
    void LoadFromJson(const nlohmann::json& j) override;
};