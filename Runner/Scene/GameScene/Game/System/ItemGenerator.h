#pragma once
#include <memory>
#include <string>
#include <DirectXMath.h>

struct GameContext;
class GameObject;

// アイテムのPrefab化と生成を担うファクトリークラス
class ItemGenerator
{
public:
    // Prefab名を指定してどんなアイテムでも生成できる汎用関数
    static std::unique_ptr<GameObject> CreateItem(GameContext& context, const std::string& prefabName,
                                                  const DirectX::XMFLOAT3& position);

    // 金塊の生成
    static std::unique_ptr<GameObject> CreateGoldenBar(GameContext& context, const DirectX::XMFLOAT3& position);

    // ティーポットの生成
    static std::unique_ptr<GameObject> CreateTeapot(GameContext& context, const DirectX::XMFLOAT3& position);

    // Fuseの生成
    static std::unique_ptr<GameObject> CreateFuse(GameContext& context, const DirectX::XMFLOAT3& position);
};