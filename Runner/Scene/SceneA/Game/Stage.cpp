#include "pch.h"
#include "Stage.h"

using namespace DirectX;

Stage::Stage()
{
}

void Stage::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // 壁の描画リソースを初期化
    m_wallResource = std::make_unique<Wall>();
    m_wallResource->Initialize(device, deviceContext);

    // ヘッダーで定義した m_mazeMap を使用するように修正
    int height = m_mazeMap.size();
    int width = m_mazeMap[0].size();

    float wallSize = 4.0f;
    float halfSize = wallSize / 2.0f;

    // マップの中心がになるように全体をずらすオフセット
    float offsetX = (width * wallSize) / 2.0f - halfSize;
    float offsetZ = (height * wallSize) / 2.0f - halfSize;

    // マップデータを読み込んで壁の行列を生成
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            float cx = x * wallSize - offsetX;
            float cz = offsetZ - y * wallSize;

            // すべてのマスに床を配置する処理
            XMFLOAT4X4 floorMatrix;
            XMMATRIX fTrans = XMMatrixTranslation(cx, -2.0f, cz);
            XMStoreFloat4x4(&floorMatrix, fTrans);
            m_floorTransforms.push_back(floorMatrix);

            // 床の当たり判定
            DirectX::BoundingBox floorBox(DirectX::XMFLOAT3(cx, -2.0f - 0.05f, cz),
                                          DirectX::XMFLOAT3(halfSize, 0.05f, halfSize));
            m_floorColliders.push_back(floorBox);

            if (m_mazeMap[y][x] == '#')
            {
                // 上方向
                if (y == 0 || m_mazeMap[y - 1][x] != '#')
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(180.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx, 0.0f, cz + halfSize);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }

                // 下方向
                if (y == height - 1 || m_mazeMap[y + 1][x] != '#')
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(0.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx, 0.0f, cz - halfSize);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }

                // 左方向
                if (x == 0 || m_mazeMap[y][x - 1] != '#')
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(90.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx - halfSize, 0.0f, cz);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }

                // 右方向
                if (x == width - 1 || m_mazeMap[y][x + 1] != '#')
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(-90.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx + halfSize, 0.0f, cz);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }

                // 壁の当たり判定
                DirectX::BoundingBox wallBox(DirectX::XMFLOAT3(cx, 0.0f, cz),
                                             DirectX::XMFLOAT3(halfSize, halfSize, halfSize));
                m_wallColliders.push_back(wallBox);
            }
        }
    }
}

void Stage::RenderWalls(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                        const DirectX::XMFLOAT3& torchColor, float torchRange, const DirectX::XMFLOAT3& cameraPos,
                        DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    // 配置されたすべての壁を描画する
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

        // 渡された値を使って、指定の場所に床を描画する
        floor->Render(gameContext, torchPos, {1, 1, 1}, 10.0f, cameraPos, view, proj, world);
    }
}

bool Stage::CheckWallCollision(const DirectX::BoundingSphere& playerSphere) const
{
    for (const auto& box : m_wallColliders)
    {
        if (box.Intersects(playerSphere))
            return true;
    }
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