#pragma once
#include <string>
#include <vector>
#include <DirectXMath.h>
#include "../MapData.h"

// マップのJSONデータの読み込み・保持・保存を専任で行うクラス
class MapManager
{
public:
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

    int GetCurrentMapIndex() const
    {
        return m_currentMapIndex;
    }
    void SetCurrentMapIndex(int index)
    {
        m_currentMapIndex = index;
    }

    // ゲーム中の最新座標をデータに同期する
    void UpdatePlayerStart(const DirectX::XMFLOAT3& pos);
    void UpdateEnemyStart(size_t index, const DirectX::XMFLOAT3& pos);
    void UpdatePrefabs(const std::vector<MapData::PrefabSpawnInfo>& prefabs);

private:
    MapManager() = default;
    ~MapManager() = default;

    std::vector<MapData> m_mapDataList;
    int m_currentMapIndex = 0;
};