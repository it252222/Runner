#include "pch.h"
#include "Stage.h"
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdlib>

using namespace DirectX;

/**
 * @brief Stageクラスのコンストラクタ。
 */
Stage::Stage()
{
}

/**
 * @brief CSVファイルからマップデータを読み込み、壁、床、天井、オブジェクトの配置と当たり判定を構築します。
 * @param context ゲーム全体の共有データ
 */
void Stage::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // 壁の描画リソースを初期化する
    m_wallResource = std::make_unique<Wall>();
    m_wallResource->Initialize(device, deviceContext);

    // CSVファイルからマップのグリッド情報を読み込んで2次元配列に格納する
    m_grid.clear();
    std::ifstream file("Resources/Map/stage1.csv");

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
                {
                    row.push_back(std::stoi(cell));
                }
            }
            if (!row.empty())
                m_grid.push_back(row);
        }
    }
    else
    {
        OutputDebugString(L"エラー：CSVファイルの読み込みに失敗しました！\n");
        return;
    }

    m_height = m_grid.size();
    if (m_height == 0)
        return;
    m_width = m_grid[0].size();

    float halfSize = WALL_SIZE / 2.0f;

    // グリッド配列を走査し、各マスに応じたオブジェクトの座標行列と当たり判定を生成する
    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            float cx = x * WALL_SIZE;
            float cz = -(y * WALL_SIZE);

            // 床の配置行列を計算し、当たり判定のボックスを生成する
            XMFLOAT4X4 floorMatrix;
            XMMATRIX fTrans = XMMatrixTranslation(cx, FLOOR_HEIGHT, cz);
            XMStoreFloat4x4(&floorMatrix, fTrans);
            m_floorTransforms.push_back(floorMatrix);

            DirectX::BoundingBox floorBox(DirectX::XMFLOAT3(cx, FLOOR_HEIGHT - 0.05f, cz),
                                          DirectX::XMFLOAT3(halfSize, 0.05f, halfSize));
            m_floorColliders.push_back(floorBox);

            // 天井は床のモデルをX軸に180度回転させて裏返し、天井の高さに配置する
            XMFLOAT4X4 ceilMatrix;
            XMMATRIX cTrans = XMMatrixRotationX(XM_PI) * XMMatrixTranslation(cx, CEILING_HEIGHT, cz);
            XMStoreFloat4x4(&ceilMatrix, cTrans);
            m_ceilingTransforms.push_back(ceilMatrix);

            // 現在のマスが「壁」の場合のみ、壁の当たり判定と描画モデルを生成する
            if (m_grid[y][x] == TILE_WALL)
            {
                DirectX::BoundingBox wallBox(DirectX::XMFLOAT3(cx, 0.0f, cz),
                                             DirectX::XMFLOAT3(halfSize, halfSize, halfSize));
                m_wallColliders.push_back(wallBox);

                // 隣接するマスが通路（壁ではない）場合に限り、その面を描画するための行列を登録する
                if (y == 0 || m_grid[y - 1][x] != TILE_WALL)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(180.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx, 0.0f, cz + halfSize);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }
                if (y == m_height - 1 || m_grid[y + 1][x] != TILE_WALL)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(0.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx, 0.0f, cz - halfSize);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }
                if (x == 0 || m_grid[y][x - 1] != TILE_WALL)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(90.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx - halfSize, 0.0f, cz);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }
                if (x == m_width - 1 || m_grid[y][x + 1] != TILE_WALL)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(-90.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx + halfSize, 0.0f, cz);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }
            }
        }
    }

    // 棚やアイテムを配置できる「壁に隣接した通路」の候補リストを作成する
    struct Candidate
    {
        int gridX, gridY;
        float rotationY;
        float offsetX, offsetZ;
    };
    std::vector<Candidate> candidates;

    for (int y = 1; y < m_height - 1; ++y)
    {
        for (int x = 1; x < m_width - 1; ++x)
        {
            if (!IsWall(x, y))
            {
                if (IsWall(x, y - 1))
                    candidates.push_back({x, y, 180.0f, 0.0f, SHELF_OFFSET});
                else if (IsWall(x, y + 1))
                    candidates.push_back({x, y, 0.0f, 0.0f, -SHELF_OFFSET});
                else if (IsWall(x - 1, y))
                    candidates.push_back({x, y, 90.0f, -SHELF_OFFSET, 0.0f});
                else if (IsWall(x + 1, y))
                    candidates.push_back({x, y, -90.0f, SHELF_OFFSET, 0.0f});
            }
        }
    }

    m_shelves.clear();
    m_goldenBars.clear();

    // 候補リストの中からランダムな場所を選び、規定数の棚と一定確率で出現する金塊を配置する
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

        // 設定された確率に基づいて棚の上に金塊をスポーンさせる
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
    {
        XMMATRIX world = XMLoadFloat4x4(&transform);
        m_wallResource->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj, world);
    }
}

/**
 * @brief マップ全体の床を描画します。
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
    {
        XMMATRIX world = XMLoadFloat4x4(&transform);
        floor->Render(gameContext, torchPos, {1, 1, 1}, 10.0f, cameraPos, view, proj, world);
    }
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
    {
        XMMATRIX world = XMLoadFloat4x4(&transform);
        ceiling->Render(gameContext, torchPos, {1, 1, 1}, 10.0f, cameraPos, view, proj, world);
    }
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
    {
        shelf->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj);
    }

    for (const auto& bar : m_goldenBars)
    {
        bar->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj);
    }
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
 * @brief プレイヤーや敵が床と衝突しているかを判定し、乗っている床のY座標を取得します。
 * @param playerSphere 判定対象の境界球
 * @param outGroundY 衝突した床の最も高いY座標が格納されます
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
    if (hit)
        outGroundY = maxY;
    return hit;
}

/**
 * @brief 2点間に壁が存在するか（視界が遮られているか）をレイキャストで判定します。
 * @param start レイの開始座標
 * @param end レイの終了座標
 * @return 途中に壁が存在すれば true を返します。
 */
bool Stage::RayCastWall(const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end) const
{
    DirectX::XMVECTOR vStart = DirectX::XMLoadFloat3(&start);
    DirectX::XMVECTOR vEnd = DirectX::XMLoadFloat3(&end);
    DirectX::XMVECTOR vDir = DirectX::XMVectorSubtract(vEnd, vStart);
    DirectX::XMVECTOR vLength = DirectX::XMVector3Length(vDir);
    float length = DirectX::XMVectorGetX(vLength);

    // 距離が極端に近い場合は判定不要とする
    if (length <= 0.0001f)
        return false;

    DirectX::XMVECTOR vDirNorm = DirectX::XMVectorDivide(vDir, vLength);

    for (const auto& box : m_wallColliders)
    {
        float dist = 0.0f;
        if (box.Intersects(vStart, vDirNorm, dist))
        {
            // 衝突地点までの距離がレイの長さより短ければ、ターゲットの間に壁があると判断する
            if (dist < length)
                return true;
        }
    }
    return false;
}

/**
 * @brief 指定されたグリッド座標が壁かどうかを判定します。
 * @param x グリッドのX座標
 * @param y グリッドのY座標
 * @return 壁であれば true を返します。
 */
bool Stage::IsWall(int x, int y) const
{
    // マップの範囲外はすべて壁として扱う
    if (x < 0 || x >= m_width || y < 0 || y >= m_height)
        return true;
    return m_grid[y][x] == TILE_WALL;
}

/**
 * @brief 指定されたグリッド座標が出口かどうかを判定します。
 * @param x グリッドのX座標
 * @param y グリッドのY座標
 * @return 出口であれば true を返します。
 */
bool Stage::IsExit(int x, int y) const
{
    if (x < 0 || x >= m_width || y < 0 || y >= m_height)
        return false;
    return m_grid[y][x] == TILE_EXIT;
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