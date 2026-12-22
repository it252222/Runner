#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <functional>
#include <DirectXMath.h>
#include <nlohmann/json.hpp>

class GameObject;
class IComponent;
class ComponentOwner;
struct GameContext;

// コンポーネントを生成する関数の型エイリアス
using ComponentFactoryFunc = std::function<std::unique_ptr<IComponent>()>;

// ゲーム内のプレハブを管理・生成するクラス
class PrefabManager
{
public:
    // シングルトンインスタンスを取得する
    static PrefabManager& GetInstance()
    {
        static PrefabManager instance;
        return instance;
    }

    // コンポーネントの生成ルールをエンジンに登録する
    void RegisterComponent(const std::string& typeName, ComponentFactoryFunc func);

    // Prefabのデータファイルをロードしてキャッシュに保存する
    bool LoadPrefab(const std::string& prefabName, const std::string& filePath);

    // キャッシュしたPrefabデータをもとに、GameObjectをインスタンス化する
    std::unique_ptr<GameObject> Instantiate(GameContext& context, const std::string& prefabName,
                                            const DirectX::XMFLOAT3& position);

    // 親オブジェクトの座標＋Prefab側のローカル座標でインスタンス化する
    std::unique_ptr<GameObject> InstantiateAsChild(GameContext& context, const std::string& prefabName,
                                                   const GameObject* parent);

    // 現在のオブジェクトをプレハブとしてファイルに保存する
    bool SavePrefab(ComponentOwner* obj, const std::string& filePath);

    // 登録されているすべてのコンポーネント名を取得する
    std::vector<std::string> GetRegisteredComponentNames() const;

    // 型名を指定してコンポーネントを動的に生成する
    std::unique_ptr<IComponent> CreateComponentByName(const std::string& typeName) const;

    // 既に存在するGameObjectに対して、プレハブのデータを適用・上書きする
    bool ApplyPrefab(GameObject* obj, GameContext& context, const std::string& prefabName);

private:
    PrefabManager() = default;

    // コンポーネント生成関数の辞書
    std::unordered_map<std::string, ComponentFactoryFunc> m_componentFactories;

    // 読み込んだPrefabのJSONデータを保持するキャッシュ辞書
    std::unordered_map<std::string, nlohmann::json> m_prefabDataCache;
};