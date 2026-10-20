#pragma once
#include <DirectXCollision.h>

// 当たり判定の窓口
class ICollisionSource
{
public:
    virtual ~ICollisionSource() = default;

    // 壁との当たり判定を行う
    virtual bool CheckWallCollision(const DirectX::BoundingSphere& sphere) const = 0;

    // 床との当たり判定を行う
    virtual bool CheckFloorCollision(const DirectX::BoundingSphere& sphere, float& outGroundY) const = 0;
};