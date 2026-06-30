#pragma once
#include "GameContext.h"
#include "Wall.h"
#include "Floor.h"
#include "Models/Shelf.h"
#include "LootObject/GoldenBarObject.h"
#include <vector>
#include <string>
#include <memory>
#include <DirectXMath.h>

class Stage
{
private:
    // 定数宣言
    static constexpr float WALL_SIZE = 4.0f;           // 1マスのサイズ
    static constexpr float FLOOR_HEIGHT = -2.0f;       // 床のY座標
    static constexpr float CEILING_HEIGHT = 2.0f;      // 天井のY座標
    static constexpr float SHELF_OFFSET = 1.5f;        // 棚の壁からの距離
    static constexpr float GOLDEN_BAR_Y_OFFSET = 1.0f; // 棚に乗せる金塊の高さ調整
    static constexpr int MAX_SHELVES = 10;             // 棚の最大生成数
    static constexpr int GOLDEN_BAR_CHANCE = 60;       // 金塊の出現確率(%)

    static constexpr int TILE_NONE = 0; // マップデータ: 床
    static constexpr int TILE_WALL = 1; // マップデータ: 壁
    static constexpr int TILE_EXIT = 2; // マップデータ: 出口

public:
    Stage();

    void Initialize(GameContext& context);

    void RenderWalls(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                     float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                     DirectX::CXMMATRIX proj);

    void RenderFloors(Floor* floor, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                      const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    void RenderCeilings(Floor* ceiling, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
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
    bool IsExit(int x, int y) const;
    void WorldToGrid(const DirectX::XMFLOAT3& worldPos, int& gridX, int& gridY) const;
    DirectX::XMFLOAT3 GridToWorld(int gridX, int gridY) const;

public:
    // アクセスが必要なオブジェクト群
    std::vector<std::unique_ptr<GoldenBarObject>> m_goldenBars;

private:
    // 内部変数（ステータス・コンポーネント）
    std::unique_ptr<Wall> m_wallResource;
    std::vector<DirectX::XMFLOAT4X4> m_wallTransforms;
    std::vector<DirectX::XMFLOAT4X4> m_floorTransforms;
    std::vector<DirectX::XMFLOAT4X4> m_ceilingTransforms;

    std::vector<DirectX::BoundingBox> m_wallColliders;
    std::vector<DirectX::BoundingBox> m_floorColliders;

    std::vector<std::vector<int>> m_grid;
    int m_width = 0;
    int m_height = 0;

    std::vector<std::unique_ptr<Shelf>> m_shelves;
};