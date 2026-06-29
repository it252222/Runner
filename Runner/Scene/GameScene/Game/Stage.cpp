#include "pch.h"
#include "Stage.h"
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdlib>

using namespace DirectX;

Stage::Stage()
{
}

void Stage::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    m_wallResource = std::make_unique<Wall>();
    m_wallResource->Initialize(device, deviceContext);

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

    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            float cx = x * WALL_SIZE;
            float cz = -(y * WALL_SIZE);

            XMFLOAT4X4 floorMatrix;
            XMMATRIX fTrans = XMMatrixTranslation(cx, FLOOR_HEIGHT, cz);
            XMStoreFloat4x4(&floorMatrix, fTrans);
            m_floorTransforms.push_back(floorMatrix);

            DirectX::BoundingBox floorBox(DirectX::XMFLOAT3(cx, FLOOR_HEIGHT - 0.05f, cz),
                                          DirectX::XMFLOAT3(halfSize, 0.05f, halfSize));
            m_floorColliders.push_back(floorBox);

            // 壁の時だけ当たり判定とモデルを生成する
            if (m_grid[y][x] == TILE_WALL)
            {
                DirectX::BoundingBox wallBox(DirectX::XMFLOAT3(cx, 0.0f, cz),
                                             DirectX::XMFLOAT3(halfSize, halfSize, halfSize));
                m_wallColliders.push_back(wallBox);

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

void Stage::RenderFloors(Floor* floor, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                         const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    for (const auto& transform : m_floorTransforms)
    {
        XMMATRIX world = XMLoadFloat4x4(&transform);
        floor->Render(gameContext, torchPos, {1, 1, 1}, 10.0f, cameraPos, view, proj, world);
    }
}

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

bool Stage::RayCastWall(const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end) const
{
    DirectX::XMVECTOR vStart = DirectX::XMLoadFloat3(&start);
    DirectX::XMVECTOR vEnd = DirectX::XMLoadFloat3(&end);
    DirectX::XMVECTOR vDir = DirectX::XMVectorSubtract(vEnd, vStart);
    DirectX::XMVECTOR vLength = DirectX::XMVector3Length(vDir);
    float length = DirectX::XMVectorGetX(vLength);
    if (length <= 0.0001f)
        return false;
    DirectX::XMVECTOR vDirNorm = DirectX::XMVectorDivide(vDir, vLength);
    for (const auto& box : m_wallColliders)
    {
        float dist = 0.0f;
        if (box.Intersects(vStart, vDirNorm, dist))
        {
            if (dist < length)
                return true;
        }
    }
    return false;
}

bool Stage::IsWall(int x, int y) const
{
    if (x < 0 || x >= m_width || y < 0 || y >= m_height)
        return true;
    return m_grid[y][x] == TILE_WALL;
}

bool Stage::IsExit(int x, int y) const
{
    if (x < 0 || x >= m_width || y < 0 || y >= m_height)
        return false;
    return m_grid[y][x] == TILE_EXIT;
}

void Stage::WorldToGrid(const DirectX::XMFLOAT3& worldPos, int& gridX, int& gridY) const
{
    gridX = static_cast<int>(std::round(worldPos.x / WALL_SIZE));
    gridY = static_cast<int>(std::round(-worldPos.z / WALL_SIZE));
}

DirectX::XMFLOAT3 Stage::GridToWorld(int gridX, int gridY) const
{
    return DirectX::XMFLOAT3(gridX * WALL_SIZE, 0.0f, -gridY * WALL_SIZE);
}