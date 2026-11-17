#include "pch.h"
#include "MapManager.h"
#include <fstream>
#include <nlohmann/json.hpp>

/**
 * @brief 指定されたJSONファイルからマップ設定データを読み込む
 * 
 * @param jsonPath 読み込むJSONファイルのパス
 */
void MapManager::LoadMapConfig(const std::string& jsonPath)
{
    m_mapDataList.clear();
    std::ifstream file(jsonPath);
    if (!file.is_open())
        return;

    nlohmann::json j;
    file >> j;

    // JSON内のマップ配列を走査してパース
    for (const auto& mapObj : j["maps"])
    {
        MapData data;
        data.name = mapObj["name"];

        // ステージ構造を構築するためのCSVファイルパス群を取得
        for (const auto& path : mapObj["csvPaths"])
            data.csvPaths.push_back(path);

        // プレイヤーの初期位置と向きを取得
        data.playerStart = {mapObj["playerStart"]["x"], mapObj["playerStart"]["y"], mapObj["playerStart"]["z"]};
        data.playerStartYaw = mapObj.value("playerStartYaw", 0.0f);

        // 敵の初期配置と巡回チェックポイント情報の取得
        if (mapObj.contains("enemies"))
        {
            for (const auto& eObj : mapObj["enemies"])
            {
                EnemyData eData;
                eData.startPos = {eObj["start"]["x"], eObj["start"]["y"], eObj["start"]["z"]};
                for (const auto& cp : eObj["checkpoints"])
                    eData.checkpoints.push_back({cp["x"], cp["y"], cp["z"]});
                data.enemies.push_back(eData);
            }
        }
        else if (mapObj.contains("enemyStart"))
        {
            EnemyData eData;
            eData.startPos = {mapObj["enemyStart"]["x"], mapObj["enemyStart"]["y"], mapObj["enemyStart"]["z"]};
            for (const auto& cp : mapObj["enemyCheckpoints"])
                eData.checkpoints.push_back({cp["x"], cp["y"], cp["z"]});
            data.enemies.push_back(eData);
        }

        // 配置予定のプレハブ情報の取得
        if (mapObj.contains("prefabs"))
        {
            for (const auto& pObj : mapObj["prefabs"])
            {
                MapData::PrefabSpawnInfo pData;
                pData.name = pObj.value("name", "");
                pData.position = {pObj["pos"]["x"], pObj["pos"]["y"], pObj["pos"]["z"]};

                if (pObj.contains("rot"))
                {
                    pData.rotation = {pObj["rot"]["x"], pObj["rot"]["y"], pObj["rot"]["z"]};
                }
                else
                {
                    pData.rotation = {0.0f, 0.0f, 0.0f}; // 古いセーブデータ用
                }

                // コンポーネントのプロパティ上書き情報が存在する場合は取得
                if (pObj.contains("componentOverrides"))
                {
                    pData.componentOverrides = pObj["componentOverrides"];
                }

                data.prefabs.push_back(pData);
            }
        }
        m_mapDataList.push_back(data);
    }
}

/**
 * @brief 現在のマップデータを元のJSONファイルへ上書き保存する
 * 
 * @param jsonPath 保存先のJSONファイルパス
 */
void MapManager::SaveMapConfig(const std::string& jsonPath)
{
    std::ifstream inFile(jsonPath);
    if (!inFile.is_open())
        return;

    nlohmann::json j;
    inFile >> j;
    inFile.close();

    // 現在のマップインデックスが有効範囲内かチェック
    if (m_currentMapIndex < 0 || static_cast<size_t>(m_currentMapIndex) >= j["maps"].size())
        return;

    auto& mapObj = j["maps"][m_currentMapIndex];
    const auto& mapData = m_mapDataList[m_currentMapIndex];

    // プレイヤーの最新開始位置をJSONに反映
    mapObj["playerStart"]["x"] = mapData.playerStart.x;
    mapObj["playerStart"]["y"] = mapData.playerStart.y;
    mapObj["playerStart"]["z"] = mapData.playerStart.z;

    // 敵の最新開始位置をJSONに反映
    if (mapObj.contains("enemies"))
    {
        for (size_t i = 0; i < mapData.enemies.size() && i < mapObj["enemies"].size(); ++i)
        {
            mapObj["enemies"][i]["start"]["x"] = mapData.enemies[i].startPos.x;
            mapObj["enemies"][i]["start"]["y"] = mapData.enemies[i].startPos.y;
            mapObj["enemies"][i]["start"]["z"] = mapData.enemies[i].startPos.z;
        }
    }
    else if (mapObj.contains("enemyStart") && !mapData.enemies.empty())
    {
        mapObj["enemyStart"]["x"] = mapData.enemies[0].startPos.x;
        mapObj["enemyStart"]["y"] = mapData.enemies[0].startPos.y;
        mapObj["enemyStart"]["z"] = mapData.enemies[0].startPos.z;
    }

    // プレハブの配置情報をJSONに反映
    nlohmann::json prefabsJson = nlohmann::json::array();
    for (const auto& pInfo : mapData.prefabs)
    {
        nlohmann::json pObj;
        pObj["name"] = pInfo.name;
        pObj["pos"] = {{"x", pInfo.position.x}, {"y", pInfo.position.y}, {"z", pInfo.position.z}};
        pObj["rot"] = {{"x", pInfo.rotation.x}, {"y", pInfo.rotation.y}, {"z", pInfo.rotation.z}};

        if (!pInfo.componentOverrides.empty())
        {
            pObj["componentOverrides"] = pInfo.componentOverrides;
        }

        prefabsJson.push_back(pObj);
    }
    mapObj["prefabs"] = prefabsJson;

    // ファイルへインデント付きで書き出し
    std::ofstream outFile(jsonPath);
    if (outFile.is_open())
    {
        outFile << j.dump(4);
    }
}

/**
 * @brief 現在選択されているマップのデータを取得する
 * 
 * @return MapDataの参照
 */
const MapData& MapManager::GetCurrentMapData() const
{
    return m_mapDataList[m_currentMapIndex];
}

/**
 * @brief マップデータが正常に読み込まれているかを判定する
 * 
 * @data 読み込まれていれば true
 */
bool MapManager::HasMapData() const
{
    return !m_mapDataList.empty();
}

/**
 * @brief プレイヤーのスタート位置データを更新する
 * 
 * @param pos 更新する新しいワールド座標
 */
void MapManager::UpdatePlayerStart(const DirectX::XMFLOAT3& pos)
{
    if (m_currentMapIndex >= 0 && m_currentMapIndex < m_mapDataList.size())
        m_mapDataList[m_currentMapIndex].playerStart = pos;
}

/**
 * @brief 指定したインデックスの敵のスタート位置データを更新する
 * 
 * @param index 敵のインデックス
 * @param pos 更新する新しいワールド座標
 */
void MapManager::UpdateEnemyStart(size_t index, const DirectX::XMFLOAT3& pos)
{
    if (m_currentMapIndex >= 0 && m_currentMapIndex < m_mapDataList.size())
    {
        if (index < m_mapDataList[m_currentMapIndex].enemies.size())
            m_mapDataList[m_currentMapIndex].enemies[index].startPos = pos;
    }
}

/**
 * @brief プレハブの配置データリストを更新する
 * 
 * @param prefabs 新しいプレハブ配置情報のリスト
 */
void MapManager::UpdatePrefabs(const std::vector<MapData::PrefabSpawnInfo>& prefabs)
{
    if (m_currentMapIndex >= 0 && m_currentMapIndex < m_mapDataList.size())
        m_mapDataList[m_currentMapIndex].prefabs = prefabs;
}