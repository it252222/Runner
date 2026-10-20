#include "pch.h"
#include "ItemGenerator.h"
#include "GameContext.h"
#include "../GameEngine/Engine/System/PrefabManager.h"
#include "../GameEngine/Engine/Component/GameObject.h"

/**
 * @brief 指定されたプレハブ名をもとに、指定座標にインスタンスを生成する
 *
 * @param context ゲームコンテキスト
 * @param prefabName 生成するプレハブの名前
 * @param position 配置するワールド座標
 * 
 * @return 生成されたオブジェクトのユニークポインタ
 */
std::unique_ptr<GameObject> ItemGenerator::CreateItem(GameContext& context, const std::string& prefabName,
                                                      const DirectX::XMFLOAT3& position)
{
    return PrefabManager::GetInstance().Instantiate(context, prefabName, position);
}

/**
 * @brief マップ上に「金塊」のプレハブを生成する
 */
std::unique_ptr<GameObject> ItemGenerator::CreateGoldenBar(GameContext& context, const DirectX::XMFLOAT3& position)
{
    return CreateItem(context, PREFAB_NAME_GOLDEN_BAR, position);
}

/**
 * @brief マップ上に「ティーポット」のプレハブを生成する
 */
std::unique_ptr<GameObject> ItemGenerator::CreateTeapot(GameContext& context, const DirectX::XMFLOAT3& position)
{
    return CreateItem(context, PREFAB_NAME_TEAPOT, position);
}

/**
 * @brief マップ上に「ヒューズ」のプレハブを生成する
 */
std::unique_ptr<GameObject> ItemGenerator::CreateFuse(GameContext& context, const DirectX::XMFLOAT3& position)
{
    return CreateItem(context, PREFAB_NAME_FUSE, position);
}