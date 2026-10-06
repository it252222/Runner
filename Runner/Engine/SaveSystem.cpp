#include "pch.h"
#include "SaveSystem.h"
#include "../GameEngine/Engine/System/JsonFileUtil.h"
#include "Scene/GameScene/Game/Stage/Stage.h"
#include <nlohmann/json.hpp>

void SaveSystem::LoadMapConfig(const std::string& jsonPath, std::vector<MapData>& outMapDataList)
{
    outMapDataList.clear();

    nlohmann::json j;
    if (!JsonFileUtil::LoadJson(jsonPath, j))
        return;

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
        outMapDataList.push_back(data);
    }
}

void SaveSystem::SaveMapConfig(const std::string& jsonPath, const std::vector<MapData>& mapDataList,
                               int currentMapIndex, Stage* stage)
{
    nlohmann::json j;
    if (!JsonFileUtil::LoadJson(jsonPath, j))
        return;

    if (currentMapIndex < 0 || static_cast<size_t>(currentMapIndex) >= j["maps"].size())
        return;
    if (static_cast<size_t>(currentMapIndex) >= mapDataList.size())
        return;

    auto& mapObj = j["maps"][currentMapIndex];
    const auto& mapData = mapDataList[currentMapIndex];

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
    if (stage)
    {
        for (const auto& obj : stage->m_dynamicObjects)
        {
            nlohmann::json pObj;
            pObj["name"] = obj->GetPrefabName().empty() ? obj->GetName() : obj->GetPrefabName();
            auto pos = obj->GetPosition();
            pObj["pos"] = {{"x", pos.x}, {"y", pos.y}, {"z", pos.z}};
            prefabsJson.push_back(pObj);
        }
    }
    mapObj["prefabs"] = prefabsJson;

    JsonFileUtil::SaveJson(jsonPath, j, 4);
}