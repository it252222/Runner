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
#include <cstdint>
#include <DirectXMath.h>

class DoorComponent;
class BoxColliderComponent;

// 迷路ステージ全体の構造（壁、床、アイテム、ギミックなど）を管理・描画するクラス
class Stage : public ICollisionSource
{
private:
    // 空間生成・配置用の定数
    static constexpr float WALL_SIZE = 4.0f;      // グリッド1マスあたりの幅・奥行きのサイズ
    static constexpr float FLOOR_HEIGHT = -2.0f;  // 1階の床の基準Y座標
    static constexpr float CEILING_HEIGHT = 2.0f; // 1階の天井の基準Y座標
    static constexpr float FLOOR_SPACING = 4.0f;  // 階層間の高さの差

    static constexpr float SHELF_OFFSET = 1.5f;  // 棚を壁際に寄せるためのオフセット
    static constexpr float ITEM_Y_OFFSET = 1.2f; // 棚の上にアイテムを乗せるための高さオフセット
    static constexpr int MAX_SHELVES = 10;       // 1階層あたりに配置される棚の最大数
    static constexpr int ITEM_SPAWN_CHANCE = 60; // 配置された棚の上にアイテムが生成される確率

    static constexpr int MAX_DOORS_PER_FLOOR = 4; // 1階層あたりに配置されるドアの最大数

    // 動的オブジェクト判定高速化用のキャッシュ構造体
    struct DynamicColliderEntry
    {
        GameObject* owner;
        DoorComponent* doorComp;
        BoxColliderComponent* boxCol;
    };

    struct DynamicDoorEntry
    {
        DoorComponent* doorComp;
        int floor;
        int gridX;
        int gridY;
    };

public:
    // タイルの種類を表す定数
    static constexpr int TILE_NONE = 0;     // 何もない通路
    static constexpr int TILE_WALL = 1;     // 壁
    static constexpr int TILE_EXIT = 2;     // 脱出用エレベーターの配置ポイント
    static constexpr int TILE_STAIRS_N = 3; // 北向きに登る階段
    static constexpr int TILE_STAIRS_E = 4; // 東向きに登る階段
    static constexpr int TILE_STAIRS_S = 5; // 南向きに登る階段
    static constexpr int TILE_STAIRS_W = 6; // 西向きに登る階段

    // 動的に配置されたゲームオブジェクトのリスト
    std::vector<std::shared_ptr<GameObject>> m_dynamicObjects;

    Stage();

    void Initialize(GameContext& context, const std::vector<std::string>& csvPaths, bool enableProcedural = true);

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
    bool HasClosedDoorAt(int floorIdx, int x, int y) const;
    void WorldToGrid(const DirectX::XMFLOAT3& worldPos, int& gridX, int& gridY) const;
    DirectX::XMFLOAT3 GridToWorld(int gridX, int gridY) const;
    Elevator* GetElevator() const
    {
        return m_elevator.get();
    }

private:
    void GenerateShelvesAndItems(GameContext& context, std::vector<uint8_t>& occupiedCells);
    void GenerateDoors(GameContext& context, std::vector<uint8_t>& occupiedCells);
    void GenerateStairs(GameContext& context);
    void EnsureDynamicCaches() const;

    std::unique_ptr<Wall> m_wallResource;                 // 壁を描画するためのリソース管理クラス
    std::vector<DirectX::XMFLOAT4X4> m_wallTransforms;    // 壁ポリゴンの配置行列リスト
    std::vector<DirectX::XMFLOAT4X4> m_floorTransforms;   // 床ポリゴンの配置行列リスト
    std::vector<DirectX::XMFLOAT4X4> m_ceilingTransforms; // 天井ポリゴンの配置行列リスト
    std::vector<DirectX::XMFLOAT4X4> m_stairTransforms;   // 階段モデルの配置行列リスト

    // 地形の固定コライダー
    std::vector<DirectX::BoundingBox> m_wallColliders;  // 壁や階段横の落下防止用コライダーリスト
    std::vector<DirectX::BoundingBox> m_floorColliders; // 床部分のコライダーリスト

    // 動的オブジェクトの検索用キャッシュ
    mutable std::vector<DynamicColliderEntry> m_cachedDynamicColliders;
    mutable std::vector<DynamicDoorEntry> m_cachedDynamicDoors;
    mutable size_t m_cachedDynamicObjectCount = static_cast<size_t>(-1);
    mutable const GameObject* m_cachedFirstDynamicObj = nullptr;
    mutable const GameObject* m_cachedLastDynamicObj = nullptr;

    // マップ全体のグリッドデータ
    std::vector<std::vector<std::vector<int>>> m_grid3D;

    // マップの全体サイズ
    int m_width = 0;  // X方向の最大グリッド数
    int m_height = 0; // Y(Z)方向の最大グリッド数
    int m_depth = 0;  // 階層数

    // ゴール地点のギミック
    std::unique_ptr<Elevator> m_elevator; // 脱出用エレベーター
};