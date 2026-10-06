#include "pch.h"
#include "PrefabManager.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ComponentOwner.h"
#include "GameContext.h"
#include <fstream>

void PrefabManager::RegisterComponent(const std::string& typeName, ComponentFactoryFunc func)
{
    m_componentFactories[typeName] = func;
}

bool PrefabManager::LoadPrefab(const std::string& prefabName, const std::string& filePath)
{
    std::ifstream file(filePath);
    if (!file.is_open())
        return false;

    nlohmann::json j;
    file >> j;
    m_prefabDataCache[prefabName] = j;
    return true;
}

std::unique_ptr<GameObject> PrefabManager::Instantiate(GameContext& context, const std::string& prefabName,
    const DirectX::XMFLOAT3& position)
{
    auto it = m_prefabDataCache.find(prefabName);
    if (it == m_prefabDataCache.end())
        return nullptr;

    const nlohmann::json& j = it->second;

    std::string objName = j.value("name", "NewPrefab");
    auto gameObject = std::make_unique<GameObject>(objName);
    gameObject->SetPosition(DirectX::SimpleMath::Vector3(position.x, position.y, position.z));
    gameObject->SetPrefabName(prefabName);

    if (j.contains("components"))
    {
        for (const auto& compJson : j["components"])
        {
            std::string type = compJson["type"];

            if (m_componentFactories.find(type) != m_componentFactories.end())
            {
                auto comp = m_componentFactories[type]();
                comp->LoadFromJson(compJson);
                comp->OnInstantiated(context);
                gameObject->AddComponent(std::move(comp));
            }
        }
    }

    return gameObject;
}

bool PrefabManager::SavePrefab(ComponentOwner* obj, const std::string& filePath)
{
    if (!obj) return false;

    namespace fs = std::filesystem;
    fs::path path(filePath);
    if (path.has_parent_path() && !fs::exists(path.parent_path()))
    {
        fs::create_directories(path.parent_path());
    }

    nlohmann::json j;

    std::string filename = filePath.substr(filePath.find_last_of("/\\") + 1);
    std::string nameWithoutExt = filename.substr(0, filename.find_last_of("."));
    j["name"] = nameWithoutExt;

    // コンポーネントの配列を作成
    nlohmann::json componentsArray = nlohmann::json::array();

    // オブジェクトについている全コンポーネントをJSONにする
    for (const auto& comp : obj->GetAllComponents())
    {
        nlohmann::json compJson = comp->SaveToJson();
        if (!compJson.empty())
        {
            componentsArray.push_back(compJson);
        }
    }
    j["components"] = componentsArray;

    // セーブした瞬間に、メモリ上のキャッシュも最新のJSONに更新する
    m_prefabDataCache[nameWithoutExt] = j;

    // ファイルに書き出し
    std::ofstream file(filePath);
    if (file.is_open())
    {
        file << j.dump(4);
        return true;
    }
    return false;
}

std::vector<std::string> PrefabManager::GetRegisteredComponentNames() const
{
    std::vector<std::string> names;
    for (const auto& pair : m_componentFactories)
    {
        names.push_back(pair.first);
    }
    return names;
}

std::unique_ptr<IComponent> PrefabManager::CreateComponentByName(const std::string& typeName) const
{
    auto it = m_componentFactories.find(typeName);
    if (it != m_componentFactories.end())
    {
        return it->second();
    }
    return nullptr;
}