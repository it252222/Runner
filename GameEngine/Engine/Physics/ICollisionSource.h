#pragma once
#include <DirectXCollision.h>

// 当たり判定の窓口となる抽象インターフェース。
class ICollisionSource
{
public:
    virtual ~ICollisionSource() = default;

    virtual bool CheckWallCollision(const DirectX::BoundingSphere& sphere) const = 0;
    virtual bool CheckFloorCollision(const DirectX::BoundingSphere& sphere, float& outGroundY) const = 0;
};