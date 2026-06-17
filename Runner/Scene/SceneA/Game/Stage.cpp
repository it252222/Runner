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
        OutputDebugString(L"ÉGÉâÅ[ÅFCSVÉtÉ@ÉCÉãÇÃì«Ç›çûÇ›Ç…é∏îsÇµÇ‹ÇµÇΩÅI\n");
        return;
    }

    m_height = m_grid.size();
    if (m_height == 0)
        return;
    m_width = m_grid[0].size();

    float wallSize = 4.0f;
    float halfSize = wallSize / 2.0f;

    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            float cx = x * wallSize;
            float cz = -(y * wallSize);

            XMFLOAT4X4 floorMatrix;
            XMMATRIX fTrans = XMMatrixTranslation(cx, -2.0f, cz);
            XMStoreFloat4x4(&floorMatrix, fTrans);
            m_floorTransforms.push_back(floorMatrix);

            DirectX::BoundingBox floorBox(DirectX::XMFLOAT3(cx, -2.0f - 0.05f, cz),
                                          DirectX::XMFLOAT3(halfSize, 0.05f, halfSize));
            m_floorColliders.push_back(floorBox);

            if (m_grid[y][x] == 1)
            {
                DirectX::BoundingBox wallBox(DirectX::XMFLOAT3(cx, 0.0f, cz),
                                             DirectX::XMFLOAT3(halfSize, halfSize, halfSize));
                m_wallColliders.push_back(wallBox);

                if (y == 0 || m_grid[y - 1][x] != 1)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(180.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx, 0.0f, cz + halfSize);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }
                if (y == m_height - 1 || m_grid[y + 1][x] != 1)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(0.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx, 0.0f, cz - halfSize);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }
                if (x == 0 || m_grid[y][x - 1] != 1)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(90.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx - halfSize, 0.0f, cz);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }
                if (x == m_width - 1 || m_grid[y][x + 1] != 1)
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
    float offsetDist = 1.5f;

    for (int y = 1; y < m_height - 1; ++y)
    {
        for (int x = 1; x < m_width - 1; ++x)
        {
            if (!IsWall(x, y))
            {
                // ÅöíIÇÃå¸Ç´Çê≥ÇµÇ¢èÛë‘Åi0Ç∆180ÅjÇ…èCê≥
                if (IsWall(x, y - 1))
                    candidates.push_back({x, y, 180.0f, 0.0f, offsetDist});
                else if (IsWall(x, y + 1))
                    candidates.push_back({x, y, 0.0f, 0.0f, -offsetDist});
                else if (IsWall(x - 1, y))
                    candidates.push_back({x, y, 90.0f, -offsetDist, 0.0f});
                else if (IsWall(x + 1, y))
                    candidates.push_back({x, y, -90.0f, offsetDist, 0.0f});
            }
        }
    }

    m_shelves.clear();
    m_goldenBars.clear();

    int numShelvesToSpawn = 10;
    for (int i = 0; i < numShelvesToSpawn; ++i)
    {
        if (candidates.empty())
            break;

        int randomIndex = rand() % candidates.size();
        Candidate chosen = candidates[randomIndex];
        candidates.erase(candidates.begin() + randomIndex);

        DirectX::XMFLOAT3 pos = GridToWorld(chosen.gridX, chosen.gridY);
        pos.y = -2.0f; // è∞ÇÃçÇÇ≥
        pos.x += chosen.offsetX;
        pos.z += chosen.offsetZ;

        // íIÇÃê∂ê¨Ç∆îzíu
        auto shelf = std::make_unique<Shelf>();
        shelf->Initialize(context, DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z),
                          DirectX::SimpleMath::Vector3(0.0f, XMConvertToRadians(chosen.rotationY), 0.0f));
        m_shelves.push_back(std::move(shelf));

        if (rand() % 100 < 60)
        {
            auto bar = std::make_unique<GoldenBarObject>();
            // Åöã‡âÚÇÃê∂ê¨éûÇ…Ç‡ÅAíIÇ∆ìØÇ∂å¸Ç´ÇìnÇ∑
            bar->Initialize(context, DirectX::SimpleMath::Vector3(pos.x, pos.y + 1.0f, pos.z),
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

    // ã‡âÚÇÃï`âÊ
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
    return m_grid[y][x] == 1;
}

void Stage::WorldToGrid(const DirectX::XMFLOAT3& worldPos, int& gridX, int& gridY) const
{
    gridX = static_cast<int>(std::round(worldPos.x / 4.0f));
    gridY = static_cast<int>(std::round(-worldPos.z / 4.0f));
}

DirectX::XMFLOAT3 Stage::GridToWorld(int gridX, int gridY) const
{
    return DirectX::XMFLOAT3(gridX * 4.0f, 0.0f, -gridY * 4.0f);
}