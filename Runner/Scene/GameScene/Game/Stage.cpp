#include "pch.h"
#include "Stage.h"
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <algorithm>

using namespace DirectX;

/**
 * @brief Stageクラスのコンストラクタ。内部のサイズ変数を初期化します。
 */
Stage::Stage()
{
}

/**
 * @brief 複数のCSVファイルから多層マップデータを読み込み、壁や斜めの階段などの空間を構築します。
 * @param context ゲーム全体の共有データ
 * @param csvPaths 読み込む各階層のCSVファイルパスのリスト
 */
void Stage::Initialize(GameContext& context, const std::vector<std::string>& csvPaths)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    m_wallResource = std::make_unique<Wall>();
    m_wallResource->Initialize(device, deviceContext);

    m_grid3D.clear();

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

    m_depth = m_grid3D.size();
    m_height = 0;
    m_width = 0;
    for (const auto& grid : m_grid3D)
    {
        if (grid.size() > m_height)
            m_height = grid.size();
        for (const auto& row : grid)
        {
            if (row.size() > m_width)
                m_width = row.size();
        }
    }

    for (auto& grid : m_grid3D)
    {
        grid.resize(m_height);
        for (auto& row : grid)
        {
            row.resize(m_width, TILE_NONE);
        }
    }

    float halfSize = WALL_SIZE / 2.0f;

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

                if (tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W)
                {
                    float rotY = 0.0f;
                    if (tile == TILE_STAIRS_E)
                        rotY = 90.0f;
                    else if (tile == TILE_STAIRS_S)
                        rotY = 180.0f;
                    else if (tile == TILE_STAIRS_W)
                        rotY = -90.0f;

                    XMFLOAT4X4 stairMatrix;
                    XMMATRIX scale = XMMatrixScaling(1.0f, 1.0f, 1.414f);
                    XMMATRIX rotX = XMMatrixRotationX(XMConvertToRadians(-45.0f));
                    XMMATRIX rotYMat = XMMatrixRotationY(XMConvertToRadians(rotY));
                    XMMATRIX trans = XMMatrixTranslation(cx, FLOOR_HEIGHT + yOffset + (FLOOR_SPACING / 2.0f), cz);

                    XMStoreFloat4x4(&stairMatrix, scale * rotX * rotYMat * trans);
                    m_stairTransforms.push_back(stairMatrix);
                }

                bool isStairsBelow = false;
                if (f > 0)
                {
                    int tileBelow = m_grid3D[f - 1][y][x];
                    if (tileBelow >= TILE_STAIRS_N && tileBelow <= TILE_STAIRS_W)
                        isStairsBelow = true;
                }

                if (tile != TILE_WALL && !(tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W) && !isStairsBelow)
                {
                    XMFLOAT4X4 floorMatrix;
                    XMStoreFloat4x4(&floorMatrix, XMMatrixTranslation(cx, FLOOR_HEIGHT + yOffset, cz));
                    m_floorTransforms.push_back(floorMatrix);

                    DirectX::BoundingBox floorBox(DirectX::XMFLOAT3(cx, FLOOR_HEIGHT + yOffset - 0.05f, cz),
                                                  DirectX::XMFLOAT3(halfSize, 0.05f, halfSize));
                    m_floorColliders.push_back(floorBox);
                }

                if (tile != TILE_WALL && !(tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W))
                {
                    XMFLOAT4X4 ceilMatrix;
                    XMStoreFloat4x4(&ceilMatrix,
                                    XMMatrixRotationX(XM_PI) * XMMatrixTranslation(cx, CEILING_HEIGHT + yOffset, cz));
                    m_ceilingTransforms.push_back(ceilMatrix);
                }

                if (tile == TILE_WALL)
                {
                    DirectX::BoundingBox wallBox(DirectX::XMFLOAT3(cx, yOffset, cz),
                                                 DirectX::XMFLOAT3(halfSize, halfSize, halfSize));
                    m_wallColliders.push_back(wallBox);

                    auto IsWallL = [&](int fy, int fx)
                    {
                        if (fx < 0 || fx >= m_width || fy < 0 || fy >= m_height)
                            return true;
                        return m_grid3D[f][fy][fx] == TILE_WALL;
                    };

                    if (!IsWallL(y - 1, x))
                    {
                        XMFLOAT4X4 wall;
                        XMStoreFloat4x4(&wall, XMMatrixRotationY(XMConvertToRadians(180.0f)) *
                                                   XMMatrixTranslation(cx, yOffset, cz + halfSize));
                        m_wallTransforms.push_back(wall);
                    }
                    if (!IsWallL(y + 1, x))
                    {
                        XMFLOAT4X4 wall;
                        XMStoreFloat4x4(&wall, XMMatrixTranslation(cx, yOffset, cz - halfSize));
                        m_wallTransforms.push_back(wall);
                    }
                    if (!IsWallL(y, x - 1))
                    {
                        XMFLOAT4X4 wall;
                        XMStoreFloat4x4(&wall, XMMatrixRotationY(XMConvertToRadians(90.0f)) *
                                                   XMMatrixTranslation(cx - halfSize, yOffset, cz));
                        m_wallTransforms.push_back(wall);
                    }
                    if (!IsWallL(y, x + 1))
                    {
                        XMFLOAT4X4 wall;
                        XMStoreFloat4x4(&wall, XMMatrixRotationY(XMConvertToRadians(-90.0f)) *
                                                   XMMatrixTranslation(cx + halfSize, yOffset, cz));
                        m_wallTransforms.push_back(wall);
                    }
                }
            }
        }
    }

    struct Candidate
    {
        int gridX, gridY;
        float rotationY, offsetX, offsetZ;
    };
    std::vector<Candidate> candidates;
    for (int y = 1; y < m_height - 1; ++y)
    {
        for (int x = 1; x < m_width - 1; ++x)
        {
            if (m_grid3D[0][y][x] != TILE_WALL)
            {
                if (m_grid3D[0][y - 1][x] == TILE_WALL)
                    candidates.push_back({x, y, 180.0f, 0.0f, SHELF_OFFSET});
                else if (m_grid3D[0][y + 1][x] == TILE_WALL)
                    candidates.push_back({x, y, 0.0f, 0.0f, -SHELF_OFFSET});
                else if (m_grid3D[0][y][x - 1] == TILE_WALL)
                    candidates.push_back({x, y, 90.0f, -SHELF_OFFSET, 0.0f});
                else if (m_grid3D[0][y][x + 1] == TILE_WALL)
                    candidates.push_back({x, y, -90.0f, SHELF_OFFSET, 0.0f});
            }
        }
    }

    m_shelves.clear();
    m_goldenBars.clear();
    for (int i = 0; i < MAX_SHELVES; ++i)
    {
        if (candidates.empty())
            break;
        int randomIndex = rand() % candidates.size();
        Candidate chosen = candidates[randomIndex];
        candidates.erase(candidates.begin() + randomIndex);

        DirectX::XMFLOAT3 pos = GridToWorld(chosen.gridX, chosen.gridY);
        pos.y = FLOOR_HEIGHT;
        pos.x += chosen.offsetX;
        pos.z += chosen.offsetZ;

        auto shelf = std::make_unique<Shelf>();
        shelf->Initialize(context, DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z),
                          DirectX::SimpleMath::Vector3(0.0f, XMConvertToRadians(chosen.rotationY), 0.0f));
        m_shelves.push_back(std::move(shelf));

        if (rand() % 100 < GOLDEN_BAR_CHANCE)
        {
            auto bar = std::make_unique<GoldenBarObject>();
            bar->Initialize(context, DirectX::SimpleMath::Vector3(pos.x, pos.y + GOLDEN_BAR_Y_OFFSET, pos.z),
                            DirectX::SimpleMath::Vector3(0.0f, XMConvertToRadians(chosen.rotationY + 90.0f), 0.0f));
            m_goldenBars.push_back(std::move(bar));
        }
    }
}

/**
 * @brief マップ全体の壁を描画します。
 * @param gameContext ゲーム全体の共有データ
 * @param torchPos 松明のワールド座標
 * @param torchColor 松明の光の色
 * @param torchRange 松明の光が届く範囲
 * @param cameraPos 現在のカメラのワールド座標
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void Stage::RenderWalls(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                        const DirectX::XMFLOAT3& torchColor, float torchRange, const DirectX::XMFLOAT3& cameraPos,
                        DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    for (const auto& transform : m_wallTransforms)
        m_wallResource->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj,
                               XMLoadFloat4x4(&transform));
}

/**
 * @brief マップ全体の床および斜めの階段を描画します。
 * @param floor 描画処理を行う床オブジェクト
 * @param gameContext ゲーム全体の共有データ
 * @param torchPos 松明のワールド座標
 * @param cameraPos 現在のカメラのワールド座標
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void Stage::RenderFloors(Floor* floor, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                         const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    for (const auto& transform : m_floorTransforms)
        floor->Render(gameContext, torchPos, {1, 1, 1}, 10.0f, cameraPos, view, proj, XMLoadFloat4x4(&transform));
    for (const auto& transform : m_stairTransforms)
        floor->Render(gameContext, torchPos, {1, 1, 1}, 10.0f, cameraPos, view, proj, XMLoadFloat4x4(&transform));
}

/**
 * @brief マップ全体の天井を描画します。
 * @param ceiling 描画処理を行う天井オブジェクト
 * @param gameContext ゲーム全体の共有データ
 * @param torchPos 松明のワールド座標
 * @param cameraPos 現在のカメラのワールド座標
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void Stage::RenderCeilings(Floor* ceiling, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                           const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    for (const auto& transform : m_ceilingTransforms)
        ceiling->Render(gameContext, torchPos, {1, 1, 1}, 10.0f, cameraPos, view, proj, XMLoadFloat4x4(&transform));
}

/**
 * @brief マップ上に配置された棚や金塊などのオブジェクトを描画します。
 * @param gameContext ゲーム全体の共有データ
 * @param torchPos 松明のワールド座標
 * @param torchColor 松明の光の色
 * @param torchRange 松明の光が届く範囲
 * @param cameraPos 現在のカメラのワールド座標
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void Stage::RenderObjects(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                          const DirectX::XMFLOAT3& torchColor, float torchRange, const DirectX::XMFLOAT3& cameraPos,
                          DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    for (const auto& shelf : m_shelves)
        shelf->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj);
    for (const auto& bar : m_goldenBars)
        bar->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj);
}

/**
 * @brief プレイヤーや敵が壁と衝突しているかを判定します。
 * @param playerSphere 判定対象の境界球
 * @return 衝突していれば true を返します。
 */
bool Stage::CheckWallCollision(const DirectX::BoundingSphere& playerSphere) const
{
    for (const auto& box : m_wallColliders)
        if (box.Intersects(playerSphere))
            return true;
    for (const auto& shelf : m_shelves)
        if (shelf->GetCollider().Intersects(playerSphere))
            return true;
    return false;
}

/**
 * @brief プレイヤーや敵が床、または階段のスロープと衝突しているかを判定し、その高さを取得します。
 * @param playerSphere 判定対象の境界球
 * @param outGroundY 衝突した床または斜面の最も高いY座標が格納されます
 * @return 衝突していれば true を返します。
 */
bool Stage::CheckFloorCollision(const DirectX::BoundingSphere& playerSphere, float& outGroundY) const
{
    bool hit = false;
    float maxY = -9999.0f;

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

    int gridX, gridY;
    WorldToGrid(playerSphere.Center, gridX, gridY);
    int baseFloor = GetFloorIndex(playerSphere.Center.y);

    for (int f = std::max(0, baseFloor - 1); f <= std::min(m_depth - 1, baseFloor + 1); ++f)
    {
        for (int yOffset = -1; yOffset <= 1; ++yOffset)
        {
            for (int xOffset = -1; xOffset <= 1; ++xOffset)
            {
                int checkX = gridX + xOffset;
                int checkY = gridY + yOffset;
                int tile = GetTile(f, checkX, checkY);

                if (tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W)
                {
                    float cx = checkX * WALL_SIZE;
                    float cz = -(checkY * WALL_SIZE);
                    float baseHeight = FLOOR_HEIGHT + f * FLOOR_SPACING;

                    float localX = playerSphere.Center.x - cx;
                    float localZ = playerSphere.Center.z - cz;

                    if (std::abs(localX) > 2.6f || std::abs(localZ) > 2.6f)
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

                    if (heightRatio < 0.0f)
                        heightRatio = 0.0f;
                    if (heightRatio > 1.0f)
                        heightRatio = 1.0f;

                    float stairY = baseHeight + heightRatio * FLOOR_SPACING;

                    bool isOnStairs = false;
                    if ((tile == TILE_STAIRS_N || tile == TILE_STAIRS_S) && std::abs(localX) < 2.2f)
                        isOnStairs = true;
                    if ((tile == TILE_STAIRS_E || tile == TILE_STAIRS_W) && std::abs(localZ) < 2.2f)
                        isOnStairs = true;

                    if (isOnStairs)
                    {
                        float playerFootY = playerSphere.Center.y - playerSphere.Radius;

                        if (stairY <= playerFootY + 0.8f && stairY >= playerFootY - 1.5f)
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
 * @brief 点から点の間に壁が存在するかをレイキャストを用いて判定します。
 * @param start レイの開始座標
 * @param end レイの終了座標
 * @return 途中に壁が存在すれば true を返します。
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
    return false;
}

/**
 * @brief 与えられたワールドのY座標から、現在いる階層のインデックスを計算します。
 * @param worldY 判定するワールドのY座標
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
 * @brief 指定された階層とグリッド座標のタイルIDを取得します。
 * @param floorIdx 階層のインデックス
 * @param x グリッドのX座標
 * @param y グリッドのY座標
 * @return タイルのID。範囲外の場合は-1を返します。
 */
int Stage::GetTile(int floorIdx, int x, int y) const
{
    if (floorIdx < 0 || floorIdx >= m_depth || x < 0 || x >= m_width || y < 0 || y >= m_height)
        return -1;
    return m_grid3D[floorIdx][y][x];
}

/**
 * @brief 敵の移動経路探索において、指定されたマスが侵入不可であるかを判定します。
 * @param floorIdx 階層のインデックス
 * @param x グリッドのX座標
 * @param y グリッドのY座標
 * @return 侵入不可であれば true を返します。
 */
bool Stage::IsWallForEnemy(int floorIdx, int x, int y) const
{
    int tile = GetTile(floorIdx, x, y);
    return tile == TILE_WALL || (tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W) || tile == -1;
}

/**
 * @brief ワールド座標からステージのグリッド座標へ変換します。
 * @param worldPos 変換元のワールド座標
 * @param gridX 変換結果のグリッドX座標
 * @param gridY 変換結果のグリッドY座標
 */
void Stage::WorldToGrid(const DirectX::XMFLOAT3& worldPos, int& gridX, int& gridY) const
{
    gridX = static_cast<int>(std::round(worldPos.x / WALL_SIZE));
    gridY = static_cast<int>(std::round(-worldPos.z / WALL_SIZE));
}

/**
 * @brief ステージのグリッド座標からワールド空間の中心座標へ変換します。
 * @param gridX 変換元のグリッドX座標
 * @param gridY 変換元のグリッドY座標
 * @return 変換されたワールド座標
 */
DirectX::XMFLOAT3 Stage::GridToWorld(int gridX, int gridY) const
{
    return DirectX::XMFLOAT3(gridX * WALL_SIZE, 0.0f, -gridY * WALL_SIZE);
}