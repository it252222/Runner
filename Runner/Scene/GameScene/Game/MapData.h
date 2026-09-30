#pragma once
#include <string>
#include <vector>
#include <DirectXMath.h>

/**
 * @brief 個別の敵の初期配置と巡回ルートの情報を保持する構造体
 */
struct EnemyData
{
    DirectX::XMFLOAT3 startPos;                 // 敵の初期配置座標
    std::vector<DirectX::XMFLOAT3> checkpoints; // 敵が巡回するチェックポイントのリスト
};

/**
 * @brief 各ステージの設定データを保持する構造体
 */
struct MapData
{
    std::string name;                  // マップの名称
    std::vector<std::string> csvPaths; // 複数の階層のCSVファイルパスのリスト
    DirectX::XMFLOAT3 playerStart;     // プレイヤーの初期配置座標
    float playerStartYaw;              // プレイヤーの初期の向き（度数法）
    std::vector<EnemyData> enemies;    // マップ内に存在するすべての敵のリスト

    struct PrefabSpawnInfo
    {
        std::string name;
        DirectX::XMFLOAT3 position;
    };
    std::vector<PrefabSpawnInfo> prefabs;
};