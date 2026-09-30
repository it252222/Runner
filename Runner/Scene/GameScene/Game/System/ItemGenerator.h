#pragma once
#include <memory>
#include <DirectXMath.h>

struct GameContext;
class GoldenBarObject;
class UtahTeapotObject;

// アイテムのPrefab化と生成を担うファクトリークラス
class ItemGenerator
{
public:
    // 金塊の生成（Prefab）
    static std::unique_ptr<GoldenBarObject> CreateGoldenBar(GameContext& context, const DirectX::XMFLOAT3& position);

    // ティーポットの生成（Prefab）
    static std::unique_ptr<UtahTeapotObject> CreateTeapot(GameContext& context, const DirectX::XMFLOAT3& position);
};