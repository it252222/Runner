#include "pch.h"
#include "MapManager.h"
#include <fstream>
#include <nlohmann/json.hpp>

void MapManager::LoadMapConfig(const std::string& jsonPath)
{
    m_mapDataList.clear();
    std::ifstream file(jsonPath);
    if (!file.is_open())
        return;

    nlohmann::json j;
    file >> j;

    for (const auto& mapObj : j["maps"])
    {
        MapData data;
        data.name = mapObj["name"];

        for (const auto& path : mapObj["csvPaths"])
            data.csvPaths.push_back(path);

        data.playerStart = {mapObj["playerStart"]["x"], mapObj["playerStart"]["y"], mapObj["playerStart"]["z"]};
        data.playerStartYaw = mapObj.value("playerStartYaw", 0.0f);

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

        if (mapObj.contains("prefabs"))
        {
            for (const auto& pObj : mapObj["prefabs"])
            {
                MapData::PrefabSpawnInfo pData;
                pData.name = pObj.value("name", "");
                pData.position = {pObj["pos"]["x"], pObj["pos"]["y"], pObj["pos"]["z"]};
                data.prefabs.push_back(pData);
            }
        }
        m_mapDataList.push_back(data);
    }
}

void MapManager::SaveMapConfig(const std::string& jsonPath)
{
    std::ifstream inFile(jsonPath);
    if (!inFile.is_open())
        return;

    nlohmann::json j;
    inFile >> j;
    inFile.close();

    if (m_currentMapIndex < 0 || static_cast<size_t>(m_currentMapIndex) >= j["maps"].size())
        return;

    auto& mapObj = j["maps"][m_currentMapIndex];
    const auto& mapData = m_mapDataList[m_currentMapIndex];

    mapObj["playerStart"]["x"] = mapData.playerStart.x;
    mapObj["playerStart"]["y"] = mapData.playerStart.y;
    mapObj["playerStart"]["z"] = mapData.playerStart.z;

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

    nlohmann::json prefabsJson = nlohmann::json::array();
    for (const auto& pInfo : mapData.prefabs)
    {
        nlohmann::json pObj;
        pObj["name"] = pInfo.name;
        pObj["pos"] = {{"x", pInfo.position.x}, {"y", pInfo.position.y}, {"z", pInfo.position.z}};
        prefabsJson.push_back(pObj);
    }
    mapObj["prefabs"] = prefabsJson;

    std::ofstream outFile(jsonPath);
    if (outFile.is_open())
    {
        outFile << j.dump(4);
    }
}

const MapData& MapManager::GetCurrentMapData() const
{
    return m_mapDataList[m_currentMapIndex];
}

bool MapManager::HasMapData() const
{
    return !m_mapDataList.empty();
}

void MapManager::UpdatePlayerStart(const DirectX::XMFLOAT3& pos)
{
    if (m_currentMapIndex >= 0 && m_currentMapIndex < m_mapDataList.size())
        m_mapDataList[m_currentMapIndex].playerStart = pos;
}

void MapManager::UpdateEnemyStart(size_t index, const DirectX::XMFLOAT3& pos)
{
    if (m_currentMapIndex >= 0 && m_currentMapIndex < m_mapDataList.size())
    {
        if (index < m_mapDataList[m_currentMapIndex].enemies.size())
            m_mapDataList[m_currentMapIndex].enemies[index].startPos = pos;
    }
}

void MapManager::UpdatePrefabs(const std::vector<MapData::PrefabSpawnInfo>& prefabs)
{
    if (m_currentMapIndex >= 0 && m_currentMapIndex < m_mapDataList.size())
        m_mapDataList[m_currentMapIndex].prefabs = prefabs;
}