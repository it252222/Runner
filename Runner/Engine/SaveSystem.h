#pragma once
#include <string>
#include <vector>
#include "Scene/GameScene/Game/MapData.h"

class Stage;

// MapConfig.jsonの読み書きを担当するクラス。
class SaveSystem
{
public:
    void LoadMapConfig(const std::string& jsonPath, std::vector<MapData>& outMapDataList) const;

    // mapDataListは呼び出し側で最新の状態(playerStart/enemies等)に更新済みである前提。
    void SaveMapConfig(const std::string& jsonPath, const std::vector<MapData>& mapDataList, int currentMapIndex,
                       Stage* stage) const;
};