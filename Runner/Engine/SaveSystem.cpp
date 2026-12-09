#include "pch.h"
#include "SaveSystem.h"
#include "../GameEngine/Engine/System/JsonFileUtil.h"
#include "Scene/GameScene/Game/Stage/Stage.h"
#include <nlohmann/json.hpp>
#include <utility>

void SaveSystem::LoadMapConfig(const std::string& jsonPath, std::vector<MapData>& outMapDataList) const
{
    outMapDataList.clear();

    nlohmann::json j;
    if (!JsonFileUtil::LoadJson(jsonPath, j))
        return;

    if (!j.contains("maps") || !j["maps"].is_array())
        return;

    const auto& mapsJson = j["maps"];
    outMapDataList.reserve(mapsJson.size());

    for (const auto& mapObj : mapsJson)
    {
        MapData data;
        data.name = mapObj.value("name", "");

        if (mapObj.contains("csvPaths") && mapObj["csvPaths"].is_array())
        {
            data.csvPaths.reserve(mapObj["csvPaths"].size());
            for (const auto& path : mapObj["csvPaths"])
                data.csvPaths.push_back(path.get<std::string>());
        }

        if (mapObj.contains("playerStart"))
        {
            const auto& ps = mapObj["playerStart"];
            data.playerStart = {ps.value("x", 0.0f), ps.value("y", 0.0f), ps.value("z", 0.0f)};
        }
        data.playerStartYaw = mapObj.value("playerStartYaw", 0.0f);

        if (mapObj.contains("enemies") && mapObj["enemies"].is_array())
        {
            data.enemies.reserve(mapObj["enemies"].size());
            for (const auto& eObj : mapObj["enemies"])
            {
                EnemyData eData;
                const auto& st = eObj["start"];
                eData.startPos = {st.value("x", 0.0f), st.value("y", 0.0f), st.value("z", 0.0f)};

                if (eObj.contains("checkpoints") && eObj["checkpoints"].is_array())
                {
                    eData.checkpoints.reserve(eObj["checkpoints"].size());
                    for (const auto& cp : eObj["checkpoints"])
                        eData.checkpoints.push_back({cp.value("x", 0.0f), cp.value("y", 0.0f), cp.value("z", 0.0f)});
                }
                data.enemies.push_back(std::move(eData));
            }
        }
        else if (mapObj.contains("enemyStart"))
        {
            EnemyData eData;
            const auto& es = mapObj["enemyStart"];
            eData.startPos = {es.value("x", 0.0f), es.value("y", 0.0f), es.value("z", 0.0f)};

            if (mapObj.contains("enemyCheckpoints") && mapObj["enemyCheckpoints"].is_array())
            {
                eData.checkpoints.reserve(mapObj["enemyCheckpoints"].size());
                for (const auto& cp : mapObj["enemyCheckpoints"])
                    eData.checkpoints.push_back({cp.value("x", 0.0f), cp.value("y", 0.0f), cp.value("z", 0.0f)});
            }
            data.enemies.push_back(std::move(eData));
        }

        if (mapObj.contains("prefabs") && mapObj["prefabs"].is_array())
        {
            data.prefabs.reserve(mapObj["prefabs"].size());
            for (const auto& pObj : mapObj["prefabs"])
            {
                MapData::PrefabSpawnInfo pData;
                pData.name = pObj.value("name", "");
                const auto& pos = pObj["pos"];
                pData.position = {pos.value("x", 0.0f), pos.value("y", 0.0f), pos.value("z", 0.0f)};
                data.prefabs.push_back(std::move(pData));
            }
        }
        outMapDataList.push_back(std::move(data));
    }
}

void SaveSystem::SaveMapConfig(const std::string& jsonPath, const std::vector<MapData>& mapDataList,
                               int currentMapIndex, Stage* stage) const
{
    nlohmann::json j;
    if (!JsonFileUtil::LoadJson(jsonPath, j))
        return;

    if (!j.contains("maps") || !j["maps"].is_array())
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

    if (mapObj.contains("enemies") && mapObj["enemies"].is_array())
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
            const std::string& prefabName = obj->GetPrefabName();
            auto pos = obj->GetPosition();

            nlohmann::json pObj;
            pObj["name"] = prefabName.empty() ? obj->GetName() : prefabName;
            pObj["pos"] = {{"x", pos.x}, {"y", pos.y}, {"z", pos.z}};
            prefabsJson.push_back(std::move(pObj));
        }
    }
    mapObj["prefabs"] = std::move(prefabsJson);

    JsonFileUtil::SaveJson(jsonPath, j, 4);
}