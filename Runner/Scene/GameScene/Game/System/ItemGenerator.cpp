#include "pch.h"
#include "ItemGenerator.h"
#include "GameContext.h"
#include "../GameEngine/Engine/System/PrefabManager.h"
#include "../GameEngine/Engine/Component/GameObject.h"

// 汎用アイテム生成
std::unique_ptr<GameObject> ItemGenerator::CreateItem(GameContext& context, const std::string& prefabName,
                                                      const DirectX::XMFLOAT3& position)
{
    return PrefabManager::GetInstance().Instantiate(context, prefabName, position);
}

std::unique_ptr<GameObject> ItemGenerator::CreateGoldenBar(GameContext& context, const DirectX::XMFLOAT3& position)
{
    // Asset Browser にある "GoldenBar.json" を呼び出す
    return CreateItem(context, "GoldenBar", position);
}

std::unique_ptr<GameObject> ItemGenerator::CreateTeapot(GameContext& context, const DirectX::XMFLOAT3& position)
{
    // Asset Browser にある "UtahTeapot.json" を呼び出す
    return CreateItem(context, "UtahTeapot", position);
}

std::unique_ptr<GameObject> ItemGenerator::CreateFuse(GameContext& context, const DirectX::XMFLOAT3& position)
{
    return CreateItem(context, "Fuse", position);
}
