#include "pch.h"
#include "MinimapUI.h"
#include <DirectXColors.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;

void MinimapUI::Initialize(ID3D11Device* device, ID3D11DeviceContext* context, Stage* stage)
{
    m_spriteBatch = std::make_unique<SpriteBatch>(context);
    m_states = std::make_unique<CommonStates>(device);

    CreateMapTexture(device, stage);
    CreateIconTexture(device);
}

void MinimapUI::CreateMapTexture(ID3D11Device* device, Stage* stage)
{
    m_mapWidth = stage->GetWidth();
    m_mapHeight = stage->GetHeight();

    std::vector<uint32_t> pixels(m_mapWidth * m_mapHeight);

    for (int y = 0; y < m_mapHeight; ++y)
    {
        for (int x = 0; x < m_mapWidth; ++x)
        {
            // 色の指定は AABBGGRR (リトルエンディアン)
            if (stage->IsWall(x, y))
            {
                pixels[y * m_mapWidth + x] = 0xCC000000; // 壁 (黒・半透明)
            }
            else if (stage->IsExit(x, y))
            {
                // ★ 追加：出口（2）なら緑色にする
                pixels[y * m_mapWidth + x] = 0xCC00FF00;
            }
            else
            {
                pixels[y * m_mapWidth + x] = 0x44FFFFFF; // 床 (白・薄い)
            }
        }
    }

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = m_mapWidth;
    desc.Height = m_mapHeight;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = pixels.data();
    initData.SysMemPitch = m_mapWidth * sizeof(uint32_t);

    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
    device->CreateTexture2D(&desc, &initData, tex.GetAddressOf());
    device->CreateShaderResourceView(tex.Get(), nullptr, m_mapTexture.ReleaseAndGetAddressOf());
}

void MinimapUI::CreateIconTexture(ID3D11Device* device)
{
    uint32_t pixel = 0xFFFFFFFF; // 真っ白
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = 1;
    desc.Height = 1;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = &pixel;
    initData.SysMemPitch = sizeof(uint32_t);

    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
    device->CreateTexture2D(&desc, &initData, tex.GetAddressOf());
    device->CreateShaderResourceView(tex.Get(), nullptr, m_iconTexture.ReleaseAndGetAddressOf());
}

Vector2 MinimapUI::WorldToMinimapPos(const Vector3& worldPos) const
{
    float gridX = worldPos.x / 4.0f;
    float gridY = -worldPos.z / 4.0f;

    float uiX = (gridX + 0.5f) * MAP_SCALE;
    float uiY = (gridY + 0.5f) * MAP_SCALE;

    return Vector2(uiX, uiY);
}

void MinimapUI::Update(const Vector3& playerPos, const std::vector<Vector3>& enemyPositions)
{
    m_playerPos = playerPos;
    m_enemyPositions = enemyPositions;
}

void MinimapUI::Render(GameContext& gameContext)
{
    // 画面右上にアンカーを設定
    auto size = gameContext.deviceResources.GetOutputSize();
    float screenWidth = static_cast<float>(size.right - size.left);
    float mapDisplayWidth = m_mapWidth * MAP_SCALE;
    float marginX = 30.0f;
    float marginY = 30.0f;

    Vector2 mapOrigin(screenWidth - mapDisplayWidth - marginX, marginY);

    // スプライトバッチの設定
    m_spriteBatch->Begin(SpriteSortMode_Deferred, m_states->NonPremultiplied(), m_states->PointClamp());

    // マップ背景
    RECT mapRect = {0, 0, m_mapWidth, m_mapHeight};
    Vector2 bgScale(MAP_SCALE, MAP_SCALE);
    m_spriteBatch->Draw(m_mapTexture.Get(), mapOrigin, &mapRect, Colors::White, 0.0f, Vector2::Zero, bgScale);

    // プレイヤー
    Vector2 playerUIPos = mapOrigin + WorldToMinimapPos(m_playerPos);
    Vector2 iconOrigin(0.5f, 0.5f);
    Vector2 iconScale(8.0f, 8.0f);
    m_spriteBatch->Draw(m_iconTexture.Get(), playerUIPos, nullptr, Colors::Cyan, 0.0f, iconOrigin, iconScale);

    // 敵
    for (const auto& enemyPos : m_enemyPositions)
    {
        Vector2 enemyUIPos = mapOrigin + WorldToMinimapPos(enemyPos);
        m_spriteBatch->Draw(m_iconTexture.Get(), enemyUIPos, nullptr, Colors::Red, 0.0f, iconOrigin, iconScale);
    }

    m_spriteBatch->End();
}