#include "pch.h"
#include "Stage.h"
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include "../GameEngine/Engine/Component/BoxColliderComponent.h"
#include "../GameEngine/Engine/System/PrefabManager.h"
#include "../Component/DoorComponent.h"
#include "../System/ItemGenerator.h"

namespace
{
    // 描画カリング用の定数
    constexpr float CULL_DISTANCE_SQ = 40.0f * 40.0f; // カメラからの直線距離の二乗によるカリング閾値
    constexpr float CULL_Z_OFFSET = -4.0f;            // カメラ背面判定用のZ座標閾値
    constexpr float OBJ_CULL_Z_OFFSET = -2.0f;        // カメラ背面判定用のZ座標閾値
    constexpr int ACTIVE_FLOOR_RANGE = 2;             // プレイヤーの現在階層から描画する階層の範囲

    // 衝突判定用の定数
    constexpr float COLLISION_FOOT_MARGIN = 1.2f;     // 壁との接触を無視する足元の高さマージン
    constexpr float COLLISION_HEAD_MARGIN = -0.2f;    // 壁との接触を無視する頭頂部の高さマージン
    constexpr float FLOOR_COLLIDER_THICKNESS = 0.05f; // 床コライダーの厚み

    // 階段処理用の定数
    constexpr float STAIRS_LOCAL_LIMIT = 2.8f;     // 階段タイル内で高さを計算するローカル範囲限界
    constexpr float STAIRS_TOLERANCE_WIDTH = 2.5f; // 階段を登れる横幅の許容範囲
    constexpr float STAIRS_STEP_UP_MAX = 0.8f;     // スムーズに登れる段差の最大高さ
    constexpr float STAIRS_STEP_DOWN_MAX = -1.5f;  // スムーズに降りれる段差の最大深さ
}

Stage::Stage()
{
}

/**
 * @brief CSVファイルからマップデータを読み込み、ステージの3Dグリッドとコライダーを構築し、アイテムを配置する
 *
 * @param context ゲーム全体の共有データ
 * @param csvPaths 読み込むマップデータのCSVファイルパスのリスト
 * @param enableProcedural 自動生成を行うかどうか
 */
void Stage::Initialize(GameContext& context, const std::vector<std::string>& csvPaths, bool enableProcedural)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    m_wallResource = std::make_unique<Wall>();
    m_wallResource->Initialize(device, deviceContext);

    m_grid3D.clear();

    // CSVファイルのパース処理
    for (const auto& path : csvPaths)
    {
        std::vector<std::vector<int>> grid2D;
        std::ifstream file(path);
        if (file.is_open())
        {
            std::string line;
            while (std::getline(file, line))
            {
                std::vector<int> row;
                std::stringstream ss(line);
                std::string cell;
                while (std::getline(ss, cell, ','))
                {
                    if (!cell.empty() && cell != "\r")
                        row.push_back(std::stoi(cell));
                }
                if (!row.empty())
                    grid2D.push_back(row);
            }
        }
        m_grid3D.push_back(grid2D);
    }

    if (m_grid3D.empty())
        return;

    // マップ全体のサイズを算出
    m_depth = static_cast<int>(m_grid3D.size());
    m_height = 0;
    m_width = 0;
    for (const auto& grid : m_grid3D)
    {
        if (static_cast<int>(grid.size()) > m_height)
            m_height = static_cast<int>(grid.size());
        for (const auto& row : grid)
        {
            if (static_cast<int>(row.size()) > m_width)
                m_width = static_cast<int>(row.size());
        }
    }

    // 配列のサイズを正規化
    for (auto& grid : m_grid3D)
    {
        grid.resize(m_height);
        for (auto& row : grid)
            row.resize(m_width, TILE_NONE);
    }

    float halfSize = WALL_SIZE / 2.0f;

    // グリッドデータをもとに3D空間のトランスフォームとコライダーを構築
    for (int f = 0; f < m_depth; ++f)
    {
        float yOffset = f * FLOOR_SPACING;

        for (int y = 0; y < m_height; ++y)
        {
            for (int x = 0; x < m_width; ++x)
            {
                float cx = x * WALL_SIZE;
                float cz = -(y * WALL_SIZE);
                int tile = m_grid3D[f][y][x];

                // 階段の処理
                if (tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W)
                {
                    float rotY = 0.0f;
                    if (tile == TILE_STAIRS_E)
                        rotY = 90.0f;
                    else if (tile == TILE_STAIRS_S)
                        rotY = 180.0f;
                    else if (tile == TILE_STAIRS_W)
                        rotY = -90.0f;

                    DirectX::XMFLOAT4X4 stairMatrix;
                    DirectX::XMMATRIX scale = DirectX::XMMatrixScaling(1.0f, 1.0f, 1.414f);
                    DirectX::XMMATRIX rotX = DirectX::XMMatrixRotationX(DirectX::XMConvertToRadians(-45.0f));
                    DirectX::XMMATRIX rotYMat = DirectX::XMMatrixRotationY(DirectX::XMConvertToRadians(rotY));
                    DirectX::XMMATRIX trans = DirectX::XMMatrixTranslation(cx, FLOOR_HEIGHT + yOffset + (FLOOR_SPACING / 2.0f), cz);

                    XMStoreFloat4x4(&stairMatrix, scale * rotX * rotYMat * trans);
                    m_stairTransforms.push_back(stairMatrix);

                    // 階段横の落下防止用コライダーを生成
                    float wallThickness = 0.2f;
                    float wallHeight = FLOOR_SPACING * 2.0f;
                    float wallY = yOffset + FLOOR_SPACING / 2.0f;

                    if (tile == TILE_STAIRS_N || tile == TILE_STAIRS_S)
                    {
                        m_wallColliders.push_back(DirectX::BoundingBox(DirectX::XMFLOAT3(cx - halfSize, wallY, cz),
                                                              DirectX::XMFLOAT3(wallThickness, wallHeight, halfSize)));
                        m_wallColliders.push_back(DirectX::BoundingBox(DirectX::XMFLOAT3(cx + halfSize, wallY, cz),
                                                              DirectX::XMFLOAT3(wallThickness, wallHeight, halfSize)));
                    }
                    else if (tile == TILE_STAIRS_E || tile == TILE_STAIRS_W)
                    {
                        m_wallColliders.push_back(DirectX::BoundingBox(DirectX::XMFLOAT3(cx, wallY, cz - halfSize),
                                                              DirectX::XMFLOAT3(halfSize, wallHeight, wallThickness)));
                        m_wallColliders.push_back(DirectX::BoundingBox(DirectX::XMFLOAT3(cx, wallY, cz + halfSize),
                                                              DirectX::XMFLOAT3(halfSize, wallHeight, wallThickness)));
                    }
                }

                // 真下の階層が階段かどうかを判定
                bool isStairsBelow = false;
                if (f > 0)
                {
                    int tileBelow = m_grid3D[f - 1][y][x];
                    if (tileBelow >= TILE_STAIRS_N && tileBelow <= TILE_STAIRS_W)
                        isStairsBelow = true;
                }

                // 床の処理
                if (tile != TILE_WALL && !(tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W) && !isStairsBelow)
                {
                    DirectX::XMFLOAT4X4 floorMatrix;
                    DirectX::XMStoreFloat4x4(&floorMatrix, DirectX::XMMatrixTranslation(cx, FLOOR_HEIGHT + yOffset, cz));
                    m_floorTransforms.push_back(floorMatrix);

                    DirectX::BoundingBox floorBox(DirectX::XMFLOAT3(cx, FLOOR_HEIGHT + yOffset - FLOOR_COLLIDER_THICKNESS, cz),
                                                 DirectX::XMFLOAT3(halfSize, FLOOR_COLLIDER_THICKNESS, halfSize));
                    m_floorColliders.push_back(floorBox);

                    // 出口の配置
                    if (tile == TILE_EXIT)
                    {
                        float rotY = 0.0f;
                        if (y + 1 < m_height && m_grid3D[f][y + 1][x] != TILE_WALL)
                            rotY = 0.0f;
                        else if (y - 1 >= 0 && m_grid3D[f][y - 1][x] != TILE_WALL)
                            rotY = 180.0f;
                        else if (x + 1 < m_width && m_grid3D[f][y][x + 1] != TILE_WALL)
                            rotY = 90.0f;
                        else if (x - 1 >= 0 && m_grid3D[f][y][x - 1] != TILE_WALL)
                            rotY = -90.0f;

                        m_elevator = std::make_unique<Elevator>();
                        m_elevator->Initialize(context, DirectX::SimpleMath::Vector3(cx, FLOOR_HEIGHT + yOffset, cz),
                                               rotY);
                    }
                }

                // 天井の処理
                if (tile != TILE_WALL && !(tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W))
                {
                    DirectX::XMFLOAT4X4 ceilMatrix;
                    // X軸に180度回転させて裏返した床を天井として配置する
                    DirectX::XMStoreFloat4x4(&ceilMatrix,
                                            DirectX::XMMatrixRotationX(DirectX::XM_PI) * DirectX::XMMatrixTranslation(cx, CEILING_HEIGHT + yOffset, cz));
                    m_ceilingTransforms.push_back(ceilMatrix);
                }

                // 壁の処理
                if (tile == TILE_WALL)
                {
                    DirectX::BoundingBox wallBox(DirectX::XMFLOAT3(cx, yOffset, cz), DirectX::XMFLOAT3(halfSize, halfSize, halfSize));
                    m_wallColliders.push_back(wallBox);

                    auto IsWallL = [&](int fy, int fx)
                    {
                        if (fx < 0 || fx >= m_width || fy < 0 || fy >= m_height)
                            return true;
                        return m_grid3D[f][fy][fx] == TILE_WALL;
                    };

                    // 隣接するマスが壁でない場合、その面にポリゴンを生成する
                    if (!IsWallL(y - 1, x))
                    {
                        DirectX::XMFLOAT4X4 wall;
                        DirectX::XMStoreFloat4x4(&wall, DirectX::XMMatrixRotationY(DirectX::XMConvertToRadians(180.0f)) *
                                                   DirectX::XMMatrixTranslation(cx, yOffset, cz + halfSize));
                        m_wallTransforms.push_back(wall);
                    }
                    if (!IsWallL(y + 1, x))
                    {
                        DirectX::XMFLOAT4X4 wall;
                        DirectX::XMStoreFloat4x4(&wall, DirectX::XMMatrixTranslation(cx, yOffset, cz - halfSize));
                        m_wallTransforms.push_back(wall);
                    }
                    if (!IsWallL(y, x - 1))
                    {
                        DirectX::XMFLOAT4X4 wall;
                        DirectX::XMStoreFloat4x4(&wall, DirectX::XMMatrixRotationY(DirectX::XMConvertToRadians(90.0f)) *
                                                   DirectX::XMMatrixTranslation(cx - halfSize, yOffset, cz));
                        m_wallTransforms.push_back(wall);
                    }
                    if (!IsWallL(y, x + 1))
                    {
                        DirectX::XMFLOAT4X4 wall;
                        DirectX::XMStoreFloat4x4(&wall, DirectX::XMMatrixRotationY(DirectX::XMConvertToRadians(-90.0f)) *
                                                   DirectX::XMMatrixTranslation(cx + halfSize, yOffset, cz));
                        m_wallTransforms.push_back(wall);
                    }
                }
            }
        }
    }

    m_dynamicObjects.clear();

    // 自動生成が有効な場合のみ、扉や棚・アイテムを自動生成する
    if (enableProcedural)
    {
        std::set<std::tuple<int, int, int>> occupiedCells;

        // 先に扉を生成し、位置を占有登録する
        GenerateDoors(context, occupiedCells);
        // その後、扉と被らないように棚とアイテムを生成する
        GenerateShelvesAndItems(context, occupiedCells);
    }
}

/**
 * @brief 棚とアイテムの自動生成を行います。
 * @param context ゲーム全体の共有データ
 * @param occupiedCells 扉などですでに占有されているグリッド座標のセット（参照渡し）
 */
void Stage::GenerateShelvesAndItems(GameContext& context, std::set<std::tuple<int, int, int>>& occupiedCells)
{
    struct Candidate
    {
        int floor;
        int gridX, gridY;
        float rotationY, offsetX, offsetZ;
    };
    std::vector<Candidate> candidates;

    // 棚を配置できる候補地を走査してリストアップ
    for (int f = 0; f < m_depth; ++f)
    {
        for (int y = 1; y < m_height - 1; ++y)
        {
            for (int x = 1; x < m_width - 1; ++x)
            {
                // すでに扉などで占有されている場所は除外
                if (occupiedCells.find({f, x, y}) != occupiedCells.end())
                    continue;

                int tile = m_grid3D[f][y][x];
                bool isStairs = (tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W);

                bool isStairsBelow =
                    (f > 0) && (m_grid3D[f - 1][y][x] >= TILE_STAIRS_N && m_grid3D[f - 1][y][x] <= TILE_STAIRS_W);
                bool isStairsAbove = (f < m_depth - 1) &&
                                     (m_grid3D[f + 1][y][x] >= TILE_STAIRS_N && m_grid3D[f + 1][y][x] <= TILE_STAIRS_W);

                if (tile != TILE_WALL && !isStairs && !isStairsBelow && !isStairsAbove)
                {
                    if (m_grid3D[f][y - 1][x] == TILE_WALL)
                        candidates.push_back({f, x, y, 180.0f, 0.0f, SHELF_OFFSET});
                    else if (m_grid3D[f][y + 1][x] == TILE_WALL)
                        candidates.push_back({f, x, y, 0.0f, 0.0f, -SHELF_OFFSET});
                    else if (m_grid3D[f][y][x - 1] == TILE_WALL)
                        candidates.push_back({f, x, y, 90.0f, -SHELF_OFFSET, 0.0f});
                    else if (m_grid3D[f][y][x + 1] == TILE_WALL)
                        candidates.push_back({f, x, y, -90.0f, SHELF_OFFSET, 0.0f});
                }
            }
        }
    }

    int totalShelvesToSpawn = MAX_SHELVES * m_depth;
    std::vector<std::unique_ptr<GameObject>> tempItems;

    // 候補地からランダムに選んで棚とアイテムをインスタンス化する
    for (int i = 0; i < totalShelvesToSpawn; ++i)
    {
        if (candidates.empty())
            break;

        int randomIndex = rand() % candidates.size();
        Candidate chosen = candidates[randomIndex];
        candidates.erase(candidates.begin() + randomIndex);

        // 配置した場所を占有リストに追加
        occupiedCells.insert({chosen.floor, chosen.gridX, chosen.gridY});

        DirectX::XMFLOAT3 pos = GridToWorld(chosen.gridX, chosen.gridY);
        pos.y = FLOOR_HEIGHT + (chosen.floor * FLOOR_SPACING);
        pos.x += chosen.offsetX;
        pos.z += chosen.offsetZ;

        if (auto prefab = PrefabManager::GetInstance().Instantiate(context, "Shelf",
                                                                   DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z)))
        {
            prefab->SetRotation(DirectX::SimpleMath::Vector3(0.0f, DirectX::XMConvertToRadians(chosen.rotationY), 0.0f));
            m_dynamicObjects.push_back(std::move(prefab));
        }

        // 確率で棚の上にアイテムを配置する
        if (rand() % 100 < ITEM_SPAWN_CHANCE)
        {
            std::vector<SpawnItemType> spawnList = {SpawnItemType::GoldenBar, SpawnItemType::UtahTeapot,
                                                    SpawnItemType::Fuse};
            SpawnItemType chosenItem = spawnList[rand() % spawnList.size()];

            DirectX::SimpleMath::Vector3 itemPos(pos.x, pos.y + ITEM_Y_OFFSET, pos.z);
            DirectX::SimpleMath::Vector3 itemRot(0.0f, DirectX::XMConvertToRadians(chosen.rotationY + 90.0f), 0.0f);

            std::unique_ptr<GameObject> prefab = nullptr;
            if (chosenItem == SpawnItemType::GoldenBar)
                prefab = ItemGenerator::CreateGoldenBar(context, itemPos);
            else if (chosenItem == SpawnItemType::UtahTeapot)
                prefab = ItemGenerator::CreateTeapot(context, itemPos);
            else if (chosenItem == SpawnItemType::Fuse)
                prefab = ItemGenerator::CreateFuse(context, itemPos);

            if (prefab)
            {
                prefab->SetRotation(itemRot);
                tempItems.push_back(std::move(prefab));
            }
        }
    }

    for (auto& item : tempItems)
    {
        m_dynamicObjects.push_back(std::move(item));
    }
}

/**
 * @brief マップ内の通路を検知し、扉を配置する
 * 
 * @param context ゲーム全体の共有データ
 * @param occupiedCells 占有されているグリッド座標のセット
 */
void Stage::GenerateDoors(GameContext& context, std::set<std::tuple<int, int, int>>& occupiedCells)
{
    struct DoorCandidate
    {
        int floor;
        int gridX, gridY;
        float rotationY;
    };
    std::vector<DoorCandidate> candidates;

    // 通路を探し出す
    for (int f = 0; f < m_depth; ++f)
    {
        for (int y = 1; y < m_height - 1; ++y)
        {
            for (int x = 1; x < m_width - 1; ++x)
            {
                // すでに棚などで占有されている場所は除外
                if (occupiedCells.find({f, x, y}) != occupiedCells.end())
                    continue;

                int tile = m_grid3D[f][y][x];

                if (tile == TILE_NONE)
                {
                    bool isStairsBelow =
                        (f > 0) && (m_grid3D[f - 1][y][x] >= TILE_STAIRS_N && m_grid3D[f - 1][y][x] <= TILE_STAIRS_W);
                    bool isStairsAbove = (f < m_depth - 1) && (m_grid3D[f + 1][y][x] >= TILE_STAIRS_N &&
                                                               m_grid3D[f + 1][y][x] <= TILE_STAIRS_W);

                    // 階段のすぐ近くにはドアを置かない
                    if (!isStairsBelow && !isStairsAbove)
                    {
                        bool isWallN = (m_grid3D[f][y - 1][x] == TILE_WALL);
                        bool isWallS = (m_grid3D[f][y + 1][x] == TILE_WALL);
                        bool isWallW = (m_grid3D[f][y][x - 1] == TILE_WALL);
                        bool isWallE = (m_grid3D[f][y][x + 1] == TILE_WALL);

                        // 東西が壁で南北が通路の場合
                        if (isWallW && isWallE && !isWallN && !isWallS)
                        {
                            candidates.push_back({f, x, y, 0.0f});
                        }
                        // 南北が壁で東西が通路の場合
                        else if (isWallN && isWallS && !isWallW && !isWallE)
                        {
                            candidates.push_back({f, x, y, 90.0f});
                        }
                    }
                }
            }
        }
    }

    int totalDoorsToSpawn = MAX_DOORS_PER_FLOOR * m_depth;

    // 候補地からランダムに選んで扉プレハブを配置
    for (int i = 0; i < totalDoorsToSpawn; ++i)
    {
        if (candidates.empty())
            break;

        int randomIndex = rand() % candidates.size();
        DoorCandidate chosen = candidates[randomIndex];
        candidates.erase(candidates.begin() + randomIndex);

        // 配置した場所を占有リストに追加
        occupiedCells.insert({chosen.floor, chosen.gridX, chosen.gridY});

        DirectX::XMFLOAT3 pos = GridToWorld(chosen.gridX, chosen.gridY);
        pos.y = FLOOR_HEIGHT + (chosen.floor * FLOOR_SPACING);

        if (auto prefab = PrefabManager::GetInstance().Instantiate(context, "DoorOut", pos))
        {
            prefab->SetRotation(DirectX::SimpleMath::Vector3(0.0f, DirectX::XMConvertToRadians(chosen.rotationY), 0.0f));
            if (auto* doorComp = prefab->GetComponent<DoorComponent>())
            {
                bool randomOpen = (rand() % 2 == 0);
                if (randomOpen)
                {
                    doorComp->ForceSetOpen(true);
                }
            }
            m_dynamicObjects.push_back(std::move(prefab));
        }
    }
}

/**
 * @brief 壁のモデルを描画する
 * 
 * @param gameContext ゲーム全体の共有データ
 * @param torchPos 光源のワールド座標
 * @param torchColor 光源のカラー
 * @param torchRange 光が届く範囲
 * @param cameraPos カメラのワールド座標
 * @param view ビュー行列
 * @param proj プロジェクション行列
 */
void Stage::RenderWalls(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                        const DirectX::XMFLOAT3& torchColor, float torchRange, const DirectX::XMFLOAT3& cameraPos,
                        DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    int playerFloor = GetFloorIndex(cameraPos.y);
    for (const auto& transform : m_wallTransforms)
    {
        // 階層・距離・カメラ背面判定によるカリング
        if (std::abs(GetFloorIndex(transform._42) - playerFloor) > ACTIVE_FLOOR_RANGE)
            continue;
        float dx = transform._41 - cameraPos.x, dz = transform._43 - cameraPos.z;
        if (dx * dx + dz * dz > CULL_DISTANCE_SQ)
            continue;
        DirectX::XMVECTOR posVec = DirectX::XMVectorSet(transform._41, transform._42, transform._43, 1.0f);
        if (DirectX::XMVectorGetZ(DirectX::XMVector4Transform(posVec, view)) < CULL_Z_OFFSET)
            continue;

        m_wallResource->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj,
                               XMLoadFloat4x4(&transform));
    }
}

/**
 * @brief 床および階段のモデルを描画する
 */
void Stage::RenderFloors(Floor* floor, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                         const DirectX::XMFLOAT3& torchColor, float torchRange, const DirectX::XMFLOAT3& cameraPos,
                         DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    int playerFloor = GetFloorIndex(cameraPos.y);
    for (const auto& transform : m_floorTransforms)
    {
        if (std::abs(GetFloorIndex(transform._42) - playerFloor) > ACTIVE_FLOOR_RANGE)
            continue;
        float dx = transform._41 - cameraPos.x, dz = transform._43 - cameraPos.z;
        if (dx * dx + dz * dz > CULL_DISTANCE_SQ)
            continue;
        DirectX::XMVECTOR posVec = DirectX::XMVectorSet(transform._41, transform._42, transform._43, 1.0f);
        if (DirectX::XMVectorGetZ(DirectX::XMVector4Transform(posVec, view)) < CULL_Z_OFFSET)
            continue;

        floor->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj, XMLoadFloat4x4(&transform));
    }
    for (const auto& transform : m_stairTransforms)
    {
        if (std::abs(GetFloorIndex(transform._42) - playerFloor) > ACTIVE_FLOOR_RANGE)
            continue;
        float dx = transform._41 - cameraPos.x, dz = transform._43 - cameraPos.z;
        if (dx * dx + dz * dz > CULL_DISTANCE_SQ)
            continue;
        DirectX::XMVECTOR posVec = DirectX::XMVectorSet(transform._41, transform._42, transform._43, 1.0f);
        if (DirectX::XMVectorGetZ(DirectX::XMVector4Transform(posVec, view)) < CULL_Z_OFFSET)
            continue;

        floor->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj, XMLoadFloat4x4(&transform));
    }
}

/**
 * @brief 天井のモデルを描画する
 */
void Stage::RenderCeilings(Floor* ceiling, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                           const DirectX::XMFLOAT3& torchColor, float torchRange, const DirectX::XMFLOAT3& cameraPos,
                           DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    int playerFloor = GetFloorIndex(cameraPos.y);
    for (const auto& transform : m_ceilingTransforms)
    {
        if (std::abs(GetFloorIndex(transform._42 - CEILING_HEIGHT + FLOOR_HEIGHT) - playerFloor) > ACTIVE_FLOOR_RANGE)
            continue;
        float dx = transform._41 - cameraPos.x, dz = transform._43 - cameraPos.z;
        if (dx * dx + dz * dz > CULL_DISTANCE_SQ)
            continue;
        DirectX::XMVECTOR posVec = DirectX::XMVectorSet(transform._41, transform._42, transform._43, 1.0f);
        if (DirectX::XMVectorGetZ(DirectX::XMVector4Transform(posVec, view)) < CULL_Z_OFFSET)
            continue;

        ceiling->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj,
                        XMLoadFloat4x4(&transform));
    }
}

/**
 * @brief ステージ上のオブジェクトを描画する
 */
void Stage::RenderObjects(GameContext& context, const DirectX::XMFLOAT3& /*torchPos*/, const DirectX::XMFLOAT3& /*torchColor*/,
                          float /*torchRange*/, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                          DirectX::CXMMATRIX proj, bool showHitboxes)
{
    int playerFloor = GetFloorIndex(cameraPos.y);

    for (auto& obj : m_dynamicObjects)
    {
        DirectX::XMFLOAT3 pos = obj->GetPosition();
        if (std::abs(GetFloorIndex(pos.y) - playerFloor) > 1)
            continue;
        float dx = pos.x - cameraPos.x, dz = pos.z - cameraPos.z;
        if (dx * dx + dz * dz > CULL_DISTANCE_SQ)
            continue;
        DirectX::XMVECTOR posVec = DirectX::XMVectorSet(pos.x, pos.y, pos.z, 1.0f);
        if (DirectX::XMVectorGetZ(DirectX::XMVector4Transform(posVec, view)) < OBJ_CULL_Z_OFFSET)
            continue;

        obj->Render(context, cameraPos, view, proj, showHitboxes);
    }

    if (m_elevator)
    {
        m_elevator->Render(context, view, proj);
    }
}

/**
 * @brief プレイヤーや敵が壁または棚と衝突しているかを判定する
 * 
 * @param playerSphere 衝突判定を行う球体
 * 
 * @return 衝突している場合は true を返す
 */
bool Stage::CheckWallCollision(const DirectX::BoundingSphere& playerSphere) const
{
    float footY = playerSphere.Center.y - playerSphere.Radius;
    float headY = playerSphere.Center.y + playerSphere.Radius;

    // 固定壁との判定
    for (const auto& box : m_wallColliders)
    {
        if (box.Intersects(playerSphere))
        {
            float wallTopY = box.Center.y + box.Extents.y;
            float wallBottomY = box.Center.y - box.Extents.y;

            // 足元または頭上のマージン内なら衝突判定を無視して乗り越え/くぐり抜けを許可
            if (wallTopY <= footY + COLLISION_FOOT_MARGIN)
                continue;
            if (wallBottomY >= headY + COLLISION_HEAD_MARGIN)
                continue;

            return true;
        }
    }

    // 動的オブジェクトとの判定
    for (const auto& obj : m_dynamicObjects)
    {
        // 扉に関する特別処理
        if (auto* doorComp = obj->GetComponent<DoorComponent>())
        {
            if (doorComp->IsOpen())
            {
                continue;
            }
        }

        for (const auto& comp : obj->GetAllComponents())
        {
            if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
            {
                if (boxCol->enabled)
                {
                    DirectX::BoundingOrientedBox obb = boxCol->GetWorldOBB(obj->GetPosition(), obj->GetRotation());
                    if (obb.Intersects(playerSphere))
                    {
                        float wallTopY = obb.Center.y + obb.Extents.y;
                        float wallBottomY = obb.Center.y - obb.Extents.y;

                        if (wallTopY <= footY + COLLISION_FOOT_MARGIN)
                            continue;
                        if (wallBottomY >= headY + COLLISION_HEAD_MARGIN)
                            continue;

                        return true;
                    }
                }
            }
        }
    }

    if (m_elevator && m_elevator->CheckCollision(playerSphere))
    {
        return true;
    }

    return false;
}

/**
 * @brief プレイヤーや敵が床、または階段のスロープと衝突しているかを判定する
 * 
 * @param playerSphere 衝突判定を行う球体
 * @param[out] outGroundY 衝突した床のY座標が格納されます
 * 
 * @return 床や階段と衝突している場合は true を返す
 */
bool Stage::CheckFloorCollision(const DirectX::BoundingSphere& playerSphere, float& outGroundY) const
{
    bool hit = false;
    float maxY = -9999.0f;

    // 固定の床コライダーとの判定
    for (const auto& box : m_floorColliders)
    {
        if (box.Intersects(playerSphere))
        {
            float topY = box.Center.y + box.Extents.y;
            if (topY > maxY)
                maxY = topY;
            hit = true;
        }
    }

    // 動的オブジェクトの上面に乗れるかの判定
    for (const auto& obj : m_dynamicObjects)
    {
        for (const auto& comp : obj->GetAllComponents())
        {
            if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
            {
                if (boxCol->enabled)
                {
                    DirectX::BoundingOrientedBox obb = boxCol->GetWorldOBB(obj->GetPosition(), obj->GetRotation());
                    if (obb.Intersects(playerSphere))
                    {
                        float topY = obb.Center.y + obb.Extents.y;
                        // 球の中心より下に上面があれば足場として扱う
                        if (topY <= playerSphere.Center.y + 0.1f)
                        {
                            if (topY > maxY)
                            {
                                maxY = topY;
                                hit = true;
                            }
                        }
                    }
                }
            }
        }
    }

    // 階段のスロープ判定
    int gridX, gridY;
    WorldToGrid(playerSphere.Center, gridX, gridY);
    int baseFloor = GetFloorIndex(playerSphere.Center.y);

    for (int f = std::max(0, baseFloor - 1); f <= std::min(m_depth - 1, baseFloor + 1); ++f)
    {
        for (int yOffset = -1; yOffset <= 1; ++yOffset)
        {
            for (int xOffset = -1; xOffset <= 1; ++xOffset)
            {
                int checkX = gridX + xOffset, checkY = gridY + yOffset;
                int tile = GetTile(f, checkX, checkY);

                if (tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W)
                {
                    float cx = checkX * WALL_SIZE, cz = -(checkY * WALL_SIZE);
                    float baseHeight = FLOOR_HEIGHT + f * FLOOR_SPACING;
                    float localX = playerSphere.Center.x - cx, localZ = playerSphere.Center.z - cz;

                    // 階段マスの中心から離れすぎている場合は計算を省く
                    if (std::abs(localX) > STAIRS_LOCAL_LIMIT || std::abs(localZ) > STAIRS_LOCAL_LIMIT)
                        continue;

                    float heightRatio = 0.0f;
                    if (tile == TILE_STAIRS_N)
                        heightRatio = (2.0f - localZ) / 4.0f;
                    else if (tile == TILE_STAIRS_S)
                        heightRatio = (localZ + 2.0f) / 4.0f;
                    else if (tile == TILE_STAIRS_E)
                        heightRatio = (localX + 2.0f) / 4.0f;
                    else if (tile == TILE_STAIRS_W)
                        heightRatio = (2.0f - localX) / 4.0f;

                    heightRatio = std::clamp(heightRatio, 0.0f, 1.0f);
                    float stairY = baseHeight + heightRatio * FLOOR_SPACING;
                    bool isOnStairs = false;

                    if ((tile == TILE_STAIRS_N || tile == TILE_STAIRS_S) && std::abs(localX) < STAIRS_TOLERANCE_WIDTH)
                        isOnStairs = true;
                    if ((tile == TILE_STAIRS_E || tile == TILE_STAIRS_W) && std::abs(localZ) < STAIRS_TOLERANCE_WIDTH)
                        isOnStairs = true;

                    if (isOnStairs)
                    {
                        float playerFootY = playerSphere.Center.y - playerSphere.Radius;
                        // 階段の高さがプレイヤーの足元の一定範囲内なら接地とみなす
                        if (stairY <= playerFootY + STAIRS_STEP_UP_MAX && stairY >= playerFootY + STAIRS_STEP_DOWN_MAX)
                        {
                            if (stairY > maxY)
                            {
                                maxY = stairY;
                                hit = true;
                            }
                        }
                    }
                }
            }
        }
    }

    if (hit)
        outGroundY = maxY;
    return hit;
}

/**
 * @brief 指定した2点間の線分が壁に遮られているか判定する
 * 
 * @param start レイの始点
 * @param end レイの終点
 * 
 * @return 間に壁が存在する場合は true を返す
 */
bool Stage::RayCastWall(const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end) const
{
    DirectX::XMVECTOR vStart = DirectX::XMLoadFloat3(&start);
    DirectX::XMVECTOR vDir = DirectX::XMVectorSubtract(DirectX::XMLoadFloat3(&end), vStart);
    float length = DirectX::XMVectorGetX(DirectX::XMVector3Length(vDir));

    if (length <= 0.0001f)
        return false;
    DirectX::XMVECTOR vDirNorm = DirectX::XMVectorDivide(vDir, DirectX::XMVectorReplicate(length));

    for (const auto& box : m_wallColliders)
    {
        float dist = 0.0f;
        if (box.Intersects(vStart, vDirNorm, dist) && dist < length)
            return true;
    }

    for (const auto& obj : m_dynamicObjects)
    {
        for (const auto& comp : obj->GetAllComponents())
        {
            if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
            {
                if (boxCol->enabled)
                {
                    DirectX::BoundingOrientedBox obb = boxCol->GetWorldOBB(obj->GetPosition(), obj->GetRotation());
                    float dist = 0.0f;
                    if (obb.Intersects(vStart, vDirNorm, dist) && dist < length)
                        return true;
                }
            }
        }
    }

    if (m_elevator && m_elevator->RayCast(start, end))
        return true;

    return false;
}

/**
 * @brief ワールド空間のY座標から、現在いる階層のインデックスを取得する
 * 
 * @param worldY ワールド空間のY座標
 * 
 * @return 階層のインデックス
 */
int Stage::GetFloorIndex(float worldY) const
{
    int f = static_cast<int>(std::round((worldY - FLOOR_HEIGHT) / FLOOR_SPACING));
    if (f < 0)
        f = 0;
    if (f >= m_depth)
        f = m_depth - 1;
    return f;
}

/**
 * @brief 指定した階層・グリッド座標のタイル情報を取得する
 * 
 * @param floorIdx 階層インデックス
 * @param x グリッドのX座標
 * @param y グリッドのY座標
 * 
 * @return タイルの種類を表すID。範囲外の場合は -1 を返す
 */
int Stage::GetTile(int floorIdx, int x, int y) const
{
    if (floorIdx < 0 || floorIdx >= m_depth || x < 0 || x >= m_width || y < 0 || y >= m_height)
        return -1;
    return m_grid3D[floorIdx][y][x];
}

/**
 * @brief 敵のAI経路探索用に、指定したグリッドが壁かどうかを判定する
 * 
 * @param floorIdx 階層インデックス
 * @param x グリッドのX座標
 * @param y グリッドのY座標
 * 
 * @return 壁、またはマップ範囲外の場合は true を返す
 */
bool Stage::IsWallForEnemy(int floorIdx, int x, int y) const
{
    int tile = GetTile(floorIdx, x, y);
    if (tile == TILE_WALL || tile == TILE_EXIT || tile == -1)
        return true;

    DirectX::XMFLOAT3 tileWorldPos = GridToWorld(x, y);
    float targetY = FLOOR_HEIGHT + (floorIdx * FLOOR_SPACING);

    // 閉まっているドアのマスは敵にとっても壁として扱う
    for (const auto& obj : m_dynamicObjects)
    {
        if (auto* doorComp = obj->GetComponent<DoorComponent>())
        {
            if (!doorComp->IsOpen())
            {
                DirectX::XMFLOAT3 doorPos = obj->GetPosition();
                if (std::abs(doorPos.y - targetY) < 1.0f)
                {
                    int doorGridX, doorGridY;
                    WorldToGrid(doorPos, doorGridX, doorGridY);
                    if (doorGridX == x && doorGridY == y)
                        return true;
                }
            }
        }
    }
    return false;
}

/**
 * @brief ワールド座標から、対応するマスのグリッド座標へ変換する
 * 
 * @param worldPos 変換元のワールド座標
 * @param[out] gridX 変換後のグリッドX座標
 * @param[out] gridY 変換後のグリッドY座標
 */
void Stage::WorldToGrid(const DirectX::XMFLOAT3& worldPos, int& gridX, int& gridY) const
{
    gridX = static_cast<int>(std::round(worldPos.x / WALL_SIZE));
    gridY = static_cast<int>(std::round(-worldPos.z / WALL_SIZE));
}

/**
 * @brief グリッド座標から、ワールド空間の基準座標へ変換する
 * 
 * @param gridX グリッドのX座標
 * @param gridY グリッドのY座標
 * 
 * @return 対応するワールド座標
 */
DirectX::XMFLOAT3 Stage::GridToWorld(int gridX, int gridY) const
{
    return DirectX::XMFLOAT3(gridX * WALL_SIZE, 0.0f, -gridY * WALL_SIZE);
}