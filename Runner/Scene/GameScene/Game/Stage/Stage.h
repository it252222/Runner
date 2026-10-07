#pragma once
#include "GameContext.h"
#include "Wall.h"
#include "Floor.h"
#include "../Models/Shelf.h"
#include "../LootObject/GoldenBarObject.h"
#include "../LootObject/UtahTeapotObject.h"
#include "Elevator.h"
#include "../GameEngine/Engine/Physics/ICollisionSource.h"
#include <vector>
#include <string>
#include <memory>
#include <DirectXMath.h>

enum class SpawnItemType
{
    GoldenBar,
    UtahTeapot,
    Fuse
};

class Stage : public ICollisionSource
{
private:
    static constexpr float WALL_SIZE = 4.0f;
    static constexpr float FLOOR_HEIGHT = -2.0f;
    static constexpr float CEILING_HEIGHT = 2.0f;
    static constexpr float FLOOR_SPACING = 4.0f;

    static constexpr float SHELF_OFFSET = 1.5f;
    static constexpr float ITEM_Y_OFFSET = 1.07f;
    static constexpr int MAX_SHELVES = 10;
    static constexpr int ITEM_SPAWN_CHANCE = 60;

    static constexpr int MAX_DOORS_PER_FLOOR = 4;

public:
    static constexpr int TILE_NONE = 0;
    static constexpr int TILE_WALL = 1;
    static constexpr int TILE_EXIT = 2;
    static constexpr int TILE_STAIRS_N = 3;
    static constexpr int TILE_STAIRS_E = 4;
    static constexpr int TILE_STAIRS_S = 5;
    static constexpr int TILE_STAIRS_W = 6;

    std::vector<std::unique_ptr<GameObject>> m_dynamicObjects; // アイテムのリスト

    Stage();
    void Initialize(GameContext& context, const std::vector<std::string>& csvPaths);

    void RenderWalls(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                     float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                     DirectX::CXMMATRIX proj);
    void RenderFloors(Floor* floor, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                      const DirectX::XMFLOAT3& torchColor, float torchRange, const DirectX::XMFLOAT3& cameraPos,
                      DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);
    void RenderCeilings(Floor* ceiling, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                        const DirectX::XMFLOAT3& torchColor, float torchRange, const DirectX::XMFLOAT3& cameraPos,
                        DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);
    void RenderObjects(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                       float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                       DirectX::CXMMATRIX proj, bool showHitboxes = false);

    bool CheckWallCollision(const DirectX::BoundingSphere& playerSphere) const override;
    bool CheckFloorCollision(const DirectX::BoundingSphere& playerSphere, float& outGroundY) const override;
    bool RayCastWall(const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end) const;

    int GetWidth() const
    {
        return m_width;
    }
    int GetHeight() const
    {
        return m_height;
    }
    int GetFloorIndex(float worldY) const;
    int GetTile(int floorIdx, int x, int y) const;
    bool IsWallForEnemy(int floorIdx, int x, int y) const;
    void WorldToGrid(const DirectX::XMFLOAT3& worldPos, int& gridX, int& gridY) const;
    DirectX::XMFLOAT3 GridToWorld(int gridX, int gridY) const;

    Elevator* GetElevator() const
    {
        return m_elevator.get();
    }

private:
    void GenerateShelvesAndItems(GameContext& context);
    void GenerateDoors(GameContext& context);

    std::unique_ptr<Wall> m_wallResource;
    std::vector<DirectX::XMFLOAT4X4> m_wallTransforms;
    std::vector<DirectX::XMFLOAT4X4> m_floorTransforms;
    std::vector<DirectX::XMFLOAT4X4> m_ceilingTransforms;
    std::vector<DirectX::XMFLOAT4X4> m_stairTransforms;

    std::vector<DirectX::BoundingBox> m_wallColliders;
    std::vector<DirectX::BoundingBox> m_floorColliders;

    std::vector<std::vector<std::vector<int>>> m_grid3D;
    int m_width = 0;
    int m_height = 0;
    int m_depth = 0;

    std::vector<std::unique_ptr<Shelf>> m_shelves;
    std::unique_ptr<Elevator> m_elevator;
};