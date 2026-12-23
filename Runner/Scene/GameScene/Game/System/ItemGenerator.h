#pragma once
#include <memory>
#include <string>
#include <vector>
#include <DirectXMath.h>

struct GameContext;
class GameObject;
class Item;

// アイテムオブジェクトの生成を担うファクトリークラス
class ItemGenerator
{
public:
    static constexpr const char* PREFAB_NAME_GOLDEN_BAR = "GoldenBar";
    static constexpr const char* PREFAB_NAME_TEAPOT = "TeaPot";
    static constexpr const char* PREFAB_NAME_FUSE = "Fuse";

    // 自動生成リストの管理
    static void RegisterAutoSpawnItem(const std::string& prefabName);
    static void ClearAutoSpawnItems();
    static void ResetAutoSpawnItems();
    static const std::vector<std::string>& GetAutoSpawnItems();

    // 自動生成リストからランダムに1つ選んでアイテムを生成する
    static std::unique_ptr<GameObject> CreateRandomItem(GameContext& context, const DirectX::XMFLOAT3& position);

    // プレハブ名を指定してアイテムを生成する
    static std::unique_ptr<GameObject> CreateItem(GameContext& context, const std::string& prefabName,
                                                  const DirectX::XMFLOAT3& position);

    // プレハブ名から対応する Item 派生クラスのインスタンスを生成する
    static std::unique_ptr<Item> CreateItemData(const std::string& prefabName);

    // 金塊の生成
    static std::unique_ptr<GameObject> CreateGoldenBar(GameContext& context, const DirectX::XMFLOAT3& position);

    // ティーポットの生成
    static std::unique_ptr<GameObject> CreateTeapot(GameContext& context, const DirectX::XMFLOAT3& position);

    // ヒューズの生成
    static std::unique_ptr<GameObject> CreateFuse(GameContext& context, const DirectX::XMFLOAT3& position);

private:
    static std::vector<std::string>& GetMutableAutoSpawnList();
};