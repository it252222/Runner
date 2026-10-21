#pragma once
#include <string>
#include <vector>
#include <DirectXMath.h>
#include "../MapData.h"

// マップのJSONデータの読み込み・保持・保存を専任で行うクラス
class MapManager
{
public:
    // シングルトンインスタンスの取得
    static MapManager& GetInstance()
    {
        static MapManager instance;
        return instance;
    }

    // JSONファイルの読み書き
    void LoadMapConfig(const std::string& jsonPath);
    void SaveMapConfig(const std::string& jsonPath);

    // マップデータの取得
    const MapData& GetCurrentMapData() const;
    bool HasMapData() const;

    // 現在のマップインデックスの取得
    int GetCurrentMapIndex() const
    {
        return m_currentMapIndex;
    }

    // 現在のマップインデックスの設定
    void SetCurrentMapIndex(int index)
    {
        m_currentMapIndex = index;
    }

    // ゲーム中の最新座標をデータに同期する
    void UpdatePlayerStart(const DirectX::XMFLOAT3& pos);
    void UpdateEnemyStart(size_t index, const DirectX::XMFLOAT3& pos);
    void UpdatePrefabs(const std::vector<MapData::PrefabSpawnInfo>& prefabs);

private:
    MapManager() = default;  // シングルトンのためコンストラクタを隠蔽
    ~MapManager() = default; // デストラクタを隠蔽

    // --- メンバー変数 ---
    std::vector<MapData> m_mapDataList; // 読み込んだ全てのマップ情報のリスト
    int m_currentMapIndex = 0;          // 現在選択されているマップのインデックス
};