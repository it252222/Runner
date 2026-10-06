#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <DirectXCollision.h>
#include <DirectXMath.h>
#include <nlohmann/json.hpp>

class SphereColliderComponent : public IComponent
{
public:
    const char* GetTypeName() const override { return "Sphere Collider"; }

    bool enabled = true;
    DirectX::XMFLOAT3 offset = { 0.0f, 0.0f, 0.0f };
    float radius = 1.0f;

    bool DrawInspector() override;

    DirectX::BoundingSphere GetWorldSphere(const DirectX::XMFLOAT3& ownerPos, const DirectX::XMFLOAT3& ownerRot = DirectX::XMFLOAT3(0, 0, 0)) const
    {
        DirectX::BoundingSphere sphere;

        DirectX::XMMATRIX rotMat = DirectX::XMMatrixRotationRollPitchYaw(ownerRot.x, ownerRot.y, ownerRot.z);
        DirectX::XMVECTOR offsetVec = DirectX::XMLoadFloat3(&offset);
        DirectX::XMVECTOR rotatedOffset = DirectX::XMVector3TransformNormal(offsetVec, rotMat);

        DirectX::XMFLOAT3 finalOffset;
        DirectX::XMStoreFloat3(&finalOffset, rotatedOffset);

        sphere.Center = DirectX::XMFLOAT3(ownerPos.x + finalOffset.x, ownerPos.y + finalOffset.y, ownerPos.z + finalOffset.z);
        sphere.Radius = radius;
        return sphere;
    }

    nlohmann::json SaveToJson() const override;
    void LoadFromJson(const nlohmann::json& j) override;
};