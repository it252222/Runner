#include "pch.h"
#include "MinimapUI.h"
#include <DirectXColors.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace
{
    // --- ミニマップ設定の定数 ---
    constexpr float MAP_SCALE = 15.0f;      // ミニマップの描画スケール（タイル1個のピクセルサイズ）
    constexpr int VISION_RADIUS = 1;        // プレイヤー周囲で視界が開放されるマスの広さ
    constexpr float WORLD_GRID_SIZE = 4.0f; // ワールド空間での1マスのサイズ（3Dモデル上のグリッド間隔）

    constexpr float UI_MARGIN_X = 30.0f; // 画面右端からの余白
    constexpr float UI_MARGIN_Y = 30.0f; // 画面上端からの余白
    constexpr float ICON_SCALE = 8.0f;   // プレイヤーや敵を示すアイコンのサイズ
}

MinimapUI::MinimapUI()
{
}

/**
 * @brief ミニマップの描画に必要なリソースや探索状態を初期化する
 *
 * @param device リソース生成用のDirect3Dデバイス
 * @param context デバイスコンテキスト
 * @param stage マップの情報を取得するためのステージポインタ
 */
void MinimapUI::Initialize(ID3D11Device* device, ID3D11DeviceContext* context, Stage* stage)
{
    m_spriteBatch = std::make_unique<SpriteBatch>(context);
    m_states = std::make_unique<CommonStates>(device);

    m_currentStage = stage;
    m_mapWidth = stage->GetWidth();
    m_mapHeight = stage->GetHeight();

    m_explored.clear();

    CreateIconTexture(device);
}

/**
 * @brief ミニマップ上でピクセルやアイコンを描画するための白無地テクスチャを生成する
 *
 * @param device リソース生成用のDirect3Dデバイス
 */
void MinimapUI::CreateIconTexture(ID3D11Device* device)
{
    uint32_t pixel = 0xFFFFFFFF;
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

/**
 * @brief ワールド空間の3D座標をミニマップUI上の2D座標に変換します。
 *
 * @param worldPos 変換元のワールド座標
 * @return ミニマップ上のローカル2D座標
 */
Vector2 MinimapUI::WorldToMinimapPos(const Vector3& worldPos) const
{
    // ワールド座標をグリッド単位に変換
    float gridX = worldPos.x / WORLD_GRID_SIZE;
    float gridY = -worldPos.z / WORLD_GRID_SIZE;

    // グリッドの中心を基準にしつつ、UI上のピクセル座標にスケーリング
    float uiX = (gridX + 0.5f) * MAP_SCALE;
    float uiY = (gridY + 0.5f) * MAP_SCALE;

    return Vector2(uiX, uiY);
}

/**
 * @brief プレイヤーや敵の位置を更新し、プレイヤーの現在階層と周囲の視界を解放します。
 *
 * @param playerPos プレイヤーの現在のワールド座標
 * @param enemyPositions 敵のワールド座標のリスト
 */
void MinimapUI::Update(const Vector3& playerPos, const std::vector<Vector3>& enemyPositions)
{
    m_playerPos = playerPos;
    m_enemyPositions = enemyPositions;

    if (m_currentStage)
    {
        // プレイヤーの現在高さを元に、いる階層を算出する
        m_currentFloorIdx = m_currentStage->GetFloorIndex(playerPos.y);

        // 未知の階層に到達した場合は、探索状態を記録する3次元配列を動的に拡張する
        if (m_currentFloorIdx >= m_explored.size())
        {
            m_explored.resize(m_currentFloorIdx + 1,
                              std::vector<std::vector<bool>>(m_mapHeight, std::vector<bool>(m_mapWidth, false)));
        }

        int pX = 0, pY = 0;
        m_currentStage->WorldToGrid(playerPos, pX, pY);

        // プレイヤーの周囲のマスを探索済みに変更する
        for (int y = -VISION_RADIUS; y <= VISION_RADIUS; ++y)
        {
            for (int x = -VISION_RADIUS; x <= VISION_RADIUS; ++x)
            {
                int targetX = pX + x;
                int targetY = pY + y;

                if (targetX >= 0 && targetX < m_mapWidth && targetY >= 0 && targetY < m_mapHeight)
                {
                    // 現在の階層のみ視界を開放する
                    m_explored[m_currentFloorIdx][targetY][targetX] = true;
                }
            }
        }
    }
}

/**
 * @brief 探索済みのマップ領域と、同じ階層にいるキャラクターを画面に描画します。
 *
 * @param gameContext ゲーム全体の共有データ
 */
void MinimapUI::Render(GameContext& gameContext)
{
    if (!m_currentStage || !m_iconTexture)
        return;
    if (m_currentFloorIdx >= m_explored.size())
        return;

    auto size = gameContext.deviceResources.GetOutputSize();
    float screenWidth = static_cast<float>(size.right - size.left);
    float mapDisplayWidth = m_mapWidth * MAP_SCALE;

    // 画面右上を基準にミニマップの原点を計算
    Vector2 mapOrigin(screenWidth - mapDisplayWidth - UI_MARGIN_X, UI_MARGIN_Y);

    m_spriteBatch->Begin(SpriteSortMode_Deferred, m_states->NonPremultiplied(), m_states->PointClamp());

    Vector2 tileScale(MAP_SCALE, MAP_SCALE);
    Vector2 tileOrigin(0.0f, 0.0f);

    // グリッドを走査し、現在の階層の探索済みのマスのみを描画する
    for (int y = 0; y < m_mapHeight; ++y)
    {
        for (int x = 0; x < m_mapWidth; ++x)
        {
            // 未探索マスは何も描画せず真っ暗にする
            if (!m_explored[m_currentFloorIdx][y][x])
                continue;

            int tile = m_currentStage->GetTile(m_currentFloorIdx, x, y);
            Color tileColor;

            if (tile == Stage::TILE_WALL)
            {
                tileColor = Color(0.0f, 0.0f, 0.0f, 0.8f);
            }
            else if (tile == Stage::TILE_EXIT)
            {
                tileColor = Color(0.0f, 1.0f, 0.0f, 0.8f);
            }
            else if (tile >= Stage::TILE_STAIRS_N && tile <= Stage::TILE_STAIRS_W)
            {
                tileColor = Color(1.0f, 1.0f, 0.0f, 0.8f); // 階段は黄色
            }
            else if (tile == Stage::TILE_NONE)
            {
                tileColor = Color(1.0f, 1.0f, 1.0f, 0.4f); // 通常の床は半透明の白
            }
            else
            {
                continue;
            }

            Vector2 pos = mapOrigin + Vector2(x * MAP_SCALE, y * MAP_SCALE);
            m_spriteBatch->Draw(m_iconTexture.Get(), pos, nullptr, tileColor, 0.0f, tileOrigin, tileScale);
        }
    }

    // プレイヤーのアイコンを描画する
    Vector2 playerUIPos = mapOrigin + WorldToMinimapPos(m_playerPos);
    Vector2 iconOrigin(0.5f, 0.5f);
    Vector2 iconScale(ICON_SCALE, ICON_SCALE);
    m_spriteBatch->Draw(m_iconTexture.Get(), playerUIPos, nullptr, Colors::Cyan, 0.0f, iconOrigin, iconScale);

    // 敵のアイコンを描画する（見えている範囲かつ同じ階層の場合のみ）
    for (const auto& enemyPos : m_enemyPositions)
    {
        if (m_currentStage->GetFloorIndex(enemyPos.y) == m_currentFloorIdx)
        {
            int eX = 0, eY = 0;
            m_currentStage->WorldToGrid(enemyPos, eX, eY);

            // 敵がいるマスが探索済みの場合のみ表示する
            if (eX >= 0 && eX < m_mapWidth && eY >= 0 && eY < m_mapHeight && m_explored[m_currentFloorIdx][eY][eX])
            {
                Vector2 enemyUIPos = mapOrigin + WorldToMinimapPos(enemyPos);
                m_spriteBatch->Draw(m_iconTexture.Get(), enemyUIPos, nullptr, Colors::Red, 0.0f, iconOrigin, iconScale);
            }
        }
    }

    m_spriteBatch->End();
}