#include "pch.h"
#include "GameInitializer.h"
#include <filesystem>
#include "../GameEngine/Engine/System/PrefabManager.h"
#include "../GameComponents.h"

/**
 * @brief Prefabシステムに必要なコンポーネント型の登録と、指定フォルダ内のJSONファイルの一括読み込みを行う
 */
void GameInitializer::RegisterComponentsAndLoadPrefabs()
{
    auto& pm = PrefabManager::GetInstance();

    // コンポーネントのファクトリ登録
    pm.RegisterComponent("RigidBody", []() { return std::make_unique<RigidBodyComponent>(); });
    pm.RegisterComponent("Sphere Collider", []() { return std::make_unique<SphereColliderComponent>(); });
    pm.RegisterComponent("Box Collider", []() { return std::make_unique<BoxColliderComponent>(); });
    pm.RegisterComponent("Mesh Renderer", []() { return std::make_unique<MeshRendererComponent>(); });
    pm.RegisterComponent("Door", []() { return std::make_unique<DoorComponent>(); });
    pm.RegisterComponent("Light", []() { return std::make_unique<LightComponent>(); });
    pm.RegisterComponent("Item", []() { return std::make_unique<ItemComponent>(); });
    pm.RegisterComponent("Area Text", []() { return std::make_unique<TutorialTextComponent>(); });

    // Prefab用JSONデータの読み込み
    namespace fs = std::filesystem;
    std::error_code ec;

    // 2つのパス候補から存在する方を選択する
    const fs::path basePath = fs::current_path(ec);
    fs::path prefabDir = basePath / "Runner" / "Resources" / "PrefabData";
    if (!fs::exists(prefabDir, ec))
    {
        prefabDir = basePath / "Resources" / "PrefabData";
    }

    // フォルダ内のすべての.jsonファイルを検索してロードする
    if (fs::exists(prefabDir, ec))
    {
        for (const auto& entry : fs::directory_iterator(prefabDir, ec))
        {
            if (entry.is_regular_file(ec) && entry.path().extension() == ".json")
            {
                // ファイル名をPrefab名として登録
                std::string prefabName = entry.path().stem().string();
                pm.LoadPrefab(prefabName, entry.path().string());
            }
        }
    }
}