#include "pch.h"
#include "GameInitializer.h"
#include <filesystem>
#include "../GameEngine/Engine/System/PrefabManager.h"
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include "../GameEngine/Engine/Component/BoxColliderComponent.h"
#include "../GameComponents.h"

/**
 * @brief Prefabシステムに必要なコンポーネント型の登録と、指定フォルダ内のJSONファイルの一括読み込みを行う
 */
void GameInitializer::RegisterComponentsAndLoadPrefabs()
{
    // コンポーネントのファクトリ登録
    PrefabManager::GetInstance().RegisterComponent("RigidBody",
                                                   []() { return std::make_unique<RigidBodyComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Sphere Collider",
                                                   []() { return std::make_unique<SphereColliderComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Box Collider",
                                                   []() { return std::make_unique<BoxColliderComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Mesh Renderer",
                                                   []() { return std::make_unique<MeshRendererComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Door", []() { return std::make_unique<DoorComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Light", []() { return std::make_unique<LightComponent>(); });

    // Prefab用JSONデータの読み込み
    namespace fs = std::filesystem;

    // 2つのパス候補から存在する方を選択する
    fs::path prefabDir = fs::current_path() / "Runner" / "Resources" / "PrefabData";
    if (!fs::exists(prefabDir))
    {
        prefabDir = fs::current_path() / "Resources" / "PrefabData";
    }

    // フォルダ内のすべての.jsonファイルを検索してロードする
    if (fs::exists(prefabDir))
    {
        for (const auto& entry : fs::directory_iterator(prefabDir))
        {
            if (entry.path().extension() == ".json")
            {
                // ファイル名をPrefab名として登録
                std::string prefabName = entry.path().stem().string();
                PrefabManager::GetInstance().LoadPrefab(prefabName, entry.path().string());
            }
        }
    }
}