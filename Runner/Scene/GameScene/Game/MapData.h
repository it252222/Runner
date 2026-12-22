#pragma once
#include <string>
#include <vector>
#include <DirectXMath.h>
#include <nlohmann/json.hpp>

/**
 * @brief 敵の初期配置および巡回情報を保持する構造体
 */
struct EnemyData
{
    DirectX::XMFLOAT3 startPos;                 // 初期配置座標
    std::vector<DirectX::XMFLOAT3> checkpoints; // チェックポイントリスト
};

/**
 * @brief ステージ全体の設定データを保持する構造体
 */
struct MapData
{
    std::string name;                  // マップ名称
    std::vector<std::string> csvPaths; // CSVファイルパリスト
    DirectX::XMFLOAT3 playerStart;     // プレイヤー初期座標
    float playerStartYaw;              // プレイヤー初期向き
    std::vector<EnemyData> enemies;    // 敵データリスト

    // プレハブ配置情報構造体
    struct PrefabSpawnInfo
    {
        std::string name = "";                           // プレハブ名称
        DirectX::XMFLOAT3 position = {0.0f, 0.0f, 0.0f}; // 配置座標
        DirectX::XMFLOAT3 rotation = {0.0f, 0.0f, 0.0f}; // 配置回転
        nlohmann::json componentOverrides;               // コンポーネントのプロパティ上書き情報
        nlohmann::json children;                         // 子オブジェクトの情報
    };
    std::vector<PrefabSpawnInfo> prefabs; // プレハブ配置リスト
};