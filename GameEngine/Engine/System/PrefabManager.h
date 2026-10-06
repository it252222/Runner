#pragma once
#include <string>
#include <unordered_map>
#include <memory>
#include <functional>
#include <DirectXMath.h>
#include <nlohmann/json.hpp>

class GameObject;
class IComponent;
class ComponentOwner;
struct GameContext;

// コンポーネントを生成する関数の型
using ComponentFactoryFunc = std::function<std::unique_ptr<IComponent>()>;

class PrefabManager
{
public:
    static PrefabManager& GetInstance()
    {
        static PrefabManager instance;
        return instance;
    }

    // コンポーネントの生成ルールをエンジンに登録する
    void RegisterComponent(const std::string& typeName, ComponentFactoryFunc func);

    // Prefabのデータファイルをロードしてキャッシュする
    bool LoadPrefab(const std::string& prefabName, const std::string& filePath);

    // キャッシュしたPrefabデータをもとに、GameObjectをインスタンス化する
    std::unique_ptr<GameObject> Instantiate(GameContext& context, const std::string& prefabName,
        const DirectX::XMFLOAT3& position);

    bool SavePrefab(ComponentOwner* obj, const std::string& filePath); // プレハブ保存用

    // エディタUIのメニュー用
    std::vector<std::string> GetRegisteredComponentNames() const;

    // 動的生成用
    std::unique_ptr<IComponent> CreateComponentByName(const std::string& typeName) const;

private:
    PrefabManager() = default;

    // "RigidBody" -> RigidBodyComponentを作る関数
    std::unordered_map<std::string, ComponentFactoryFunc> m_componentFactories;

    // 読み込んだPrefabのJSONデータを保持する辞書
    std::unordered_map<std::string, nlohmann::json> m_prefabDataCache;
};