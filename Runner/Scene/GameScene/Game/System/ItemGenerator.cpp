#include "pch.h"
#include "ItemGenerator.h"
#include "GameContext.h"
#include "../LootObject/Item.h"
#include "../GameEngine/Engine/System/PrefabManager.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include <algorithm>
#include <cstdlib>

namespace
{
    // 自動生成の抽選対象となるプレハブ名リスト（ここに名前を追加すると自動生成に加わる）
    const std::vector<std::string> DEFAULT_AUTO_SPAWN_ITEMS = {
        ItemGenerator::PREFAB_NAME_GOLDEN_BAR,
        ItemGenerator::PREFAB_NAME_TEAPOT,
        ItemGenerator::PREFAB_NAME_FUSE,
    };
}

/**
 * @brief 自動生成リストの内部実体を取得する
 */
std::vector<std::string>& ItemGenerator::GetMutableAutoSpawnList()
{
    static std::vector<std::string> s_autoSpawnItems = DEFAULT_AUTO_SPAWN_ITEMS;
    return s_autoSpawnItems;
}

/**
 * @brief 自動生成の抽選対象リストにプレハブ名を追加する
 *
 * @param prefabName 登録するプレハブ名
 */
void ItemGenerator::RegisterAutoSpawnItem(const std::string& prefabName)
{
    if (prefabName.empty())
        return;

    auto& list = GetMutableAutoSpawnList();
    if (std::find(list.begin(), list.end(), prefabName) == list.end())
    {
        list.push_back(prefabName);
    }
}

/**
 * @brief 自動生成の抽選対象リストを空にする
 */
void ItemGenerator::ClearAutoSpawnItems()
{
    GetMutableAutoSpawnList().clear();
}

/**
 * @brief 自動生成の抽選対象リストを初期状態に戻す
 */
void ItemGenerator::ResetAutoSpawnItems()
{
    GetMutableAutoSpawnList() = DEFAULT_AUTO_SPAWN_ITEMS;
}

/**
 * @brief 現在登録されている自動生成対象プレハブ名の一覧を取得する
 */
const std::vector<std::string>& ItemGenerator::GetAutoSpawnItems()
{
    return GetMutableAutoSpawnList();
}

/**
 * @brief 登録済みの自動生成リストからランダムに1つ選んでインスタンスを生成する
 *
 * @param context ゲームコンテキスト
 * @param position 配置するワールド座標
 *
 * @return 生成されたオブジェクトのユニークポインタ
 */
std::unique_ptr<GameObject> ItemGenerator::CreateRandomItem(GameContext& context, const DirectX::XMFLOAT3& position)
{
    const auto& list = GetMutableAutoSpawnList();
    if (list.empty())
        return nullptr;

    const size_t randomIndex = static_cast<size_t>(std::rand()) % list.size();
    return CreateItem(context, list[randomIndex], position);
}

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
    auto obj = PrefabManager::GetInstance().Instantiate(context, prefabName, position);
    if (obj)
    {
        // 自動生成されたアイテムはマップ設定へ保存しない
        obj->SetExcludedFromSave(true);
    }
    return obj;
}

/**
 * @brief プレハブ名から対応する Item 派生クラスのインスタンスを生成する
 *
 * @param prefabName 取得元のプレハブ名
 *
 * @return 対応する Item 派生クラスのユニークポインタ
 */
std::unique_ptr<Item> ItemGenerator::CreateItemData(const std::string& prefabName)
{
    if (prefabName == PREFAB_NAME_GOLDEN_BAR)
        return std::make_unique<GoldenBarItem>();
    if (prefabName == PREFAB_NAME_TEAPOT)
        return std::make_unique<UtahTeapotItem>();
    if (prefabName == PREFAB_NAME_FUSE)
        return std::make_unique<FuseItem>();
    // if (prefabName == "USB")
    //     return std::make_unique<USBItem>();

    return nullptr;
}

/**
 * @brief マップ上に金塊のプレハブを生成する
 */
std::unique_ptr<GameObject> ItemGenerator::CreateGoldenBar(GameContext& context, const DirectX::XMFLOAT3& position)
{
    return CreateItem(context, PREFAB_NAME_GOLDEN_BAR, position);
}

/**
 * @brief マップ上にティーポットのプレハブを生成する
 */
std::unique_ptr<GameObject> ItemGenerator::CreateTeapot(GameContext& context, const DirectX::XMFLOAT3& position)
{
    return CreateItem(context, PREFAB_NAME_TEAPOT, position);
}

/**
 * @brief マップ上にヒューズのプレハブを生成する
 */
std::unique_ptr<GameObject> ItemGenerator::CreateFuse(GameContext& context, const DirectX::XMFLOAT3& position)
{
    return CreateItem(context, PREFAB_NAME_FUSE, position);
}