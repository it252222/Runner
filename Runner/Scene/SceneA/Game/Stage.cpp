#include "pch.h"
#include "Stage.h"
#include <string>
#include <vector>
#include <fstream> // ★追加：ファイル読み込み用
#include <sstream> // ★追加：文字列の分割用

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

    // =========================================================
    // ★ 修正：CSVファイルからマップデータを読み込む
    // =========================================================
    std::vector<std::vector<int>> mazeMap; // 1=壁, 0=通路 を保存する2次元配列

    // CSVファイルを開く（ファイルパスは環境に合わせて調整してください）
    std::ifstream file("Resources/Map/stage1.csv");

    if (file.is_open())
    {
        std::string line;
        while (std::getline(file, line)) // 1行ずつ読み込む
        {
            std::vector<int> row;
            std::stringstream ss(line);
            std::string cell;

            while (std::getline(ss, cell, ',')) // カンマ(,)で分割する
            {
                // 空文字や改行コード等のゴミを処理して数値(int)に変換
                if (!cell.empty() && cell != "\r")
                {
                    row.push_back(std::stoi(cell));
                }
            }
            if (!row.empty())
            {
                mazeMap.push_back(row);
            }
        }
    }
    else
    {
        // CSVの読み込みに失敗した場合は、エラーを出すか仮のマップを作る
        OutputDebugString(L"エラー：CSVファイルの読み込みに失敗しました！\n");
        return;
    }

    // =========================================================
    // 以降は、読み込んだ mazeMap を使って壁と床を配置する処理
    // =========================================================
    int height = mazeMap.size();
    if (height == 0)
        return;
    int width = mazeMap[0].size();

    float wallSize = 4.0f;
    float halfSize = wallSize / 2.0f;
    float offsetX = (width * wallSize) / 2.0f - halfSize;
    float offsetZ = (height * wallSize) / 2.0f - halfSize;

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            float cx = x * wallSize - offsetX;
            float cz = offsetZ - y * wallSize;

            // すべてのマスに床と床コライダーを配置
            XMFLOAT4X4 floorMatrix;
            XMMATRIX fTrans = XMMatrixTranslation(cx, -2.0f, cz);
            XMStoreFloat4x4(&floorMatrix, fTrans);
            m_floorTransforms.push_back(floorMatrix);

            DirectX::BoundingBox floorBox(DirectX::XMFLOAT3(cx, -2.0f - 0.05f, cz),
                                          DirectX::XMFLOAT3(halfSize, 0.05f, halfSize));
            m_floorColliders.push_back(floorBox);

            if (mazeMap[y][x] == 1)
            {
                // 壁のコライダー
                DirectX::BoundingBox wallBox(DirectX::XMFLOAT3(cx, 0.0f, cz),
                                             DirectX::XMFLOAT3(halfSize, halfSize, halfSize));
                m_wallColliders.push_back(wallBox);

                // 上 (Z+) 方向
                if (y == 0 || mazeMap[y - 1][x] != 1)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(180.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx, 0.0f, cz + halfSize);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }

                // 下 (Z-) 方向
                if (y == height - 1 || mazeMap[y + 1][x] != 1)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(0.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx, 0.0f, cz - halfSize);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }

                // 左 (X-) 方向
                if (x == 0 || mazeMap[y][x - 1] != 1)
                {
                    XMFLOAT4X4 wall;
                    XMMATRIX rot = XMMatrixRotationY(XMConvertToRadians(90.0f));
                    XMMATRIX trans = XMMatrixTranslation(cx - halfSize, 0.0f, cz);
                    XMStoreFloat4x4(&wall, rot * trans);
                    m_wallTransforms.push_back(wall);
                }

                // 右 (X+) 方向
                if (x == width - 1 || mazeMap[y][x + 1] != 1)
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