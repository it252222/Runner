// Stage.h
#pragma once
#include "GameContext.h"
#include "Wall.h"
#include "Floor.h"
#include "Models/Shelf.h"
#include "LootObject/GoldenBarObject.h" // ★追加
#include <vector>
#include <string>
#include <memory>
#include <DirectXMath.h>

class Stage
{
public:
    Stage();
    void Initialize(GameContext& context);

    void RenderWalls(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                     float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                     DirectX::CXMMATRIX proj);

    void RenderFloors(Floor* floor, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                      const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    void RenderObjects(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                       float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                       DirectX::CXMMATRIX proj);

    bool CheckWallCollision(const DirectX::BoundingSphere& playerSphere) const;
    bool CheckFloorCollision(const DirectX::BoundingSphere& playerSphere, float& outGroundY) const;
    bool RayCastWall(const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end) const;

    int GetWidth() const
    {
        return m_width;
    }
    int GetHeight() const
    {
        return m_height;
    }
    bool IsWall(int x, int y) const;
    void WorldToGrid(const DirectX::XMFLOAT3& worldPos, int& gridX, int& gridY) const;
    DirectX::XMFLOAT3 GridToWorld(int gridX, int gridY) const;

    // ★追加：配置された金塊のリスト（Playerからアクセスするためpublicに配置）
    std::vector<std::unique_ptr<GoldenBarObject>> m_goldenBars;

private:
    const std::vector<std::string> m_mazeMap = {"###########", "#.........#", "#.#######.#", "#.#.....#.#",
                                                "#.#.###.#.#", "#.#...#.#.#", "#.###.#.#.#", "#.....#...#",
                                                "#########.#", "#.........#", "###########"};

    std::unique_ptr<Wall> m_wallResource;
    std::vector<DirectX::XMFLOAT4X4> m_wallTransforms;
    std::vector<DirectX::XMFLOAT4X4> m_floorTransforms;

    std::vector<DirectX::BoundingBox> m_wallColliders;
    std::vector<DirectX::BoundingBox> m_floorColliders;

    std::vector<std::vector<int>> m_grid;
    int m_width = 0;
    int m_height = 0;

    std::vector<std::unique_ptr<Shelf>> m_shelves;
};