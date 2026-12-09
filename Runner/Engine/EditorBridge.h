#pragma once
#include <vector>
#include <memory>
#include <string>
#include <DirectXMath.h>
#include "../GameEngine/EditorSelection.h"

class Stage;
class Player;
class Enemy;
struct GameContext;

class EditorBridge
{
public:
    std::vector<SelectedObjectInfo> GetHierarchyObjects(Stage* stage, Player* player,
                                                        std::vector<std::unique_ptr<Enemy>>& enemies);
    void CreateEmptyObject(Stage* stage);
    void SpawnPrefabInScene(GameContext& context, Stage* stage, const std::string& prefabName);
    bool Raycast(const Stage* stage, const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& dir, float& outDist,
                 std::string& outName, DirectX::XMFLOAT3& outPos) const;
};