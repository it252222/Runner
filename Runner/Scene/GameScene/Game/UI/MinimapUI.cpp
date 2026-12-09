#include "pch.h"
#include "MinimapUI.h"
#include <Windows.h>
#include <DirectXColors.h>
#include <algorithm>

namespace
{
    // ミニマップ設定の定数
    constexpr float BASE_MAP_SCALE = 15.0f; // 基準となるミニマップの描画スケール
    constexpr int VISION_RADIUS = 1;        // プレイヤー周囲で視界が開放されるマスの広さ
    constexpr float WORLD_GRID_SIZE = 4.0f; // ワールド空間での1マスのサイズ

    constexpr float BASE_UI_MARGIN_X = 30.0f; // 基準となる画面右端からの余白
    constexpr float BASE_UI_MARGIN_Y = 70.0f; // 基準となる画面上端からの余白
    constexpr float BASE_ICON_SCALE = 8.0f;   // 基準となるアイコンのサイズ

    constexpr float REFERENCE_SCREEN_WIDTH = 1920.0f; // 論理画面面積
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
    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context);
    m_states = std::make_unique<DirectX::CommonStates>(device);

    m_currentStage = stage;
    m_mapWidth = stage ? stage->GetWidth() : 0;
    m_mapHeight = stage ? stage->GetHeight() : 0;

    m_explored.clear();
    m_floorBounds.clear();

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
    if (SUCCEEDED(device->CreateTexture2D(&desc, &initData, tex.GetAddressOf())))
    {
        device->CreateShaderResourceView(tex.Get(), nullptr, m_iconTexture.ReleaseAndGetAddressOf());
    }
}

/**
 * @brief 指定された階層インデックス分の探索配列と出口位置キャッシュを確保する
 */
void MinimapUI::EnsureFloorAllocated(int floorIdx)
{
    if (floorIdx < 0 || m_mapWidth <= 0 || m_mapHeight <= 0)
        return;

    const size_t requiredFloors = static_cast<size_t>(floorIdx + 1);
    if (m_floorBounds.size() >= requiredFloors)
        return;

    const size_t prevFloors = m_floorBounds.size();
    const size_t floorStride = static_cast<size_t>(m_mapWidth * m_mapHeight);

    m_explored.resize(requiredFloors * floorStride, 0);
    m_floorBounds.resize(requiredFloors);

    // 新規確保された階層の出口タイルを検出して初期表示範囲へ登録
    if (m_currentStage)
    {
        for (size_t f = prevFloors; f < requiredFloors; ++f)
        {
            FloorBounds& bounds = m_floorBounds[f];
            bounds.minX = m_mapWidth;
            bounds.maxX = -1;
            bounds.minY = m_mapHeight;
            bounds.maxY = -1;
            bounds.hasContent = false;

            const int fi = static_cast<int>(f);
            for (int y = 0; y < m_mapHeight; ++y)
            {
                for (int x = 0; x < m_mapWidth; ++x)
                {
                    if (m_currentStage->GetTile(fi, x, y) == Stage::TILE_EXIT)
                    {
                        bounds.minX = std::min(bounds.minX, x);
                        bounds.maxX = std::max(bounds.maxX, x);
                        bounds.minY = std::min(bounds.minY, y);
                        bounds.maxY = std::max(bounds.maxY, y);
                        bounds.hasContent = true;
                    }
                }
            }
        }
    }
}

/**
 * @brief ワールド空間の3D座標をミニマップUI上の2D座標に変換する
 *
 * @param worldPos 変換元のワールド座標
 * @return ミニマップ上のローカル2D座標
 */
DirectX::SimpleMath::Vector2 MinimapUI::WorldToMinimapPos(const DirectX::SimpleMath::Vector3& worldPos,
                                                          float currentScale) const
{
    // ワールド座標をグリッド単位に変換
    float gridX = worldPos.x / WORLD_GRID_SIZE;
    float gridY = -worldPos.z / WORLD_GRID_SIZE;

    // グリッドの中心を基準にしつつ、UI上のピクセル座標にスケーリング
    float uiX = (gridX + 0.5f) * currentScale;
    float uiY = (gridY + 0.5f) * currentScale;

    return DirectX::SimpleMath::Vector2(uiX, uiY);
}

/**
 * @brief プレイヤーや敵の位置を更新し、プレイヤーの周囲の視界を解放する
 *
 * @param playerPos プレイヤーの現在のワールド座標
 * @param enemyPositions 敵のワールド座標のリスト
 */
void MinimapUI::Update(const DirectX::SimpleMath::Vector3& playerPos,
                       const std::vector<DirectX::SimpleMath::Vector3>& enemyPositions)
{
    m_playerPos = playerPos;
    m_enemyPositions = enemyPositions;

    if (m_currentStage && m_mapWidth > 0 && m_mapHeight > 0)
    {
        m_currentFloorIdx = m_currentStage->GetFloorIndex(playerPos.y);
        if (m_currentFloorIdx < 0)
            return;

        EnsureFloorAllocated(m_currentFloorIdx);

        int pX = 0, pY = 0;
        m_currentStage->WorldToGrid(playerPos, pX, pY);

        const size_t floorOffset = static_cast<size_t>(m_currentFloorIdx * m_mapWidth * m_mapHeight);
        FloorBounds& bounds = m_floorBounds[static_cast<size_t>(m_currentFloorIdx)];

        // プレイヤーの周囲のマスのみを探索済みに変更し、表示範囲を増分更新する
        for (int y = -VISION_RADIUS; y <= VISION_RADIUS; ++y)
        {
            int targetY = pY + y;
            if (targetY < 0 || targetY >= m_mapHeight)
                continue;

            const size_t rowOffset = floorOffset + static_cast<size_t>(targetY * m_mapWidth);
            for (int x = -VISION_RADIUS; x <= VISION_RADIUS; ++x)
            {
                int targetX = pX + x;
                if (targetX < 0 || targetX >= m_mapWidth)
                    continue;

                size_t idx = rowOffset + static_cast<size_t>(targetX);
                if (m_explored[idx] == 0)
                {
                    m_explored[idx] = 1;
                    bounds.minX = std::min(bounds.minX, targetX);
                    bounds.maxX = std::max(bounds.maxX, targetX);
                    bounds.minY = std::min(bounds.minY, targetY);
                    bounds.maxY = std::max(bounds.maxY, targetY);
                    bounds.hasContent = true;
                }
            }
        }
    }
}

/**
 * @brief 探索済みのマップ領域と、キャラクター・出口の位置を描画します。
 *
 * @param gameContext ゲーム全体の共有データ
 */
void MinimapUI::Render(GameContext& gameContext)
{
    if (!m_currentStage || !m_iconTexture)
        return;
    if (m_currentFloorIdx < 0 || static_cast<size_t>(m_currentFloorIdx) >= m_floorBounds.size())
        return;

    auto size = gameContext.deviceResources.GetOutputSize();
    float screenWidth = static_cast<float>(size.right - size.left);

    // 現在の画面幅と基準幅の比率を計算し、UIスケールを決定する
    float uiScaleRatio = screenWidth / REFERENCE_SCREEN_WIDTH;

    // スケール比率を適用した現在の描画パラメータ
    float currentMapScale = BASE_MAP_SCALE * uiScaleRatio;
    float currentMarginX = BASE_UI_MARGIN_X * uiScaleRatio;
    float currentMarginY = BASE_UI_MARGIN_Y * uiScaleRatio;
    float currentIconScale = BASE_ICON_SCALE * uiScaleRatio;

    // キャッシュ済み探索境界をベースに表示範囲を算出
    const FloorBounds& cachedBounds = m_floorBounds[static_cast<size_t>(m_currentFloorIdx)];
    int minX = cachedBounds.minX;
    int maxX = cachedBounds.maxX;
    int minY = cachedBounds.minY;
    int maxY = cachedBounds.maxY;
    bool hasVisibleContent = cachedBounds.hasContent;

    // 敵の位置も常時表示対象のため範囲に含める
    for (const auto& enemyPos : m_enemyPositions)
    {
        if (m_currentStage->GetFloorIndex(enemyPos.y) == m_currentFloorIdx)
        {
            int eX = 0, eY = 0;
            m_currentStage->WorldToGrid(enemyPos, eX, eY);
            if (eX >= 0 && eX < m_mapWidth && eY >= 0 && eY < m_mapHeight)
            {
                minX = std::min(minX, eX);
                maxX = std::max(maxX, eX);
                minY = std::min(minY, eY);
                maxY = std::max(maxY, eY);
                hasVisibleContent = true;
            }
        }
    }

    if (!hasVisibleContent)
        return;

    // 実際の描画範囲のグリッド幅と高さ
    int activeWidth = maxX - minX + 1;
    int activeHeight = maxY - minY + 1;

    float actualDisplayWidth = activeWidth * currentMapScale;

    // minX, minYのマスが指定位置に来るように座標調整
    DirectX::SimpleMath::Vector2 mapOrigin(screenWidth - actualDisplayWidth - currentMarginX - (minX * currentMapScale),
                                           currentMarginY - (minY * currentMapScale));

    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->NonPremultiplied(), m_states->PointClamp());

    DirectX::SimpleMath::Vector2 tileScale(currentMapScale, currentMapScale);
    DirectX::SimpleMath::Vector2 tileOrigin(0.0f, 0.0f);

    // 背景の黒板を描画
    float bgPadding = 10.0f * uiScaleRatio;
    DirectX::SimpleMath::Vector2 bgPos(screenWidth - actualDisplayWidth - currentMarginX - bgPadding,
                                       currentMarginY - bgPadding);
    DirectX::SimpleMath::Vector2 bgScale(actualDisplayWidth + (bgPadding * 2.0f),
                                         (activeHeight * currentMapScale) + (bgPadding * 2.0f));
    m_spriteBatch->Draw(m_iconTexture.Get(), bgPos, nullptr, DirectX::SimpleMath::Color(0.0f, 0.0f, 0.0f, 0.5f), 0.0f,
                        tileOrigin, bgScale);

    // 可視範囲のグリッドのみを走査し、探索済みのマスと出口を描画する
    const size_t floorOffset = static_cast<size_t>(m_currentFloorIdx * m_mapWidth * m_mapHeight);
    for (int y = minY; y <= maxY; ++y)
    {
        const size_t rowOffset = floorOffset + static_cast<size_t>(y * m_mapWidth);
        for (int x = minX; x <= maxX; ++x)
        {
            int tile = m_currentStage->GetTile(m_currentFloorIdx, x, y);

            // 出口マスは未探索でも常時緑色で表示
            if (tile == Stage::TILE_EXIT)
            {
                DirectX::SimpleMath::Vector2 pos =
                    mapOrigin + DirectX::SimpleMath::Vector2(x * currentMapScale, y * currentMapScale);
                m_spriteBatch->Draw(m_iconTexture.Get(), pos, nullptr,
                                    DirectX::SimpleMath::Color(0.0f, 1.0f, 0.0f, 0.8f), 0.0f, tileOrigin, tileScale);
                continue;
            }

            // 出口以外のマスはプレイヤーが歩いた場所のみ描画
            if (m_explored[rowOffset + static_cast<size_t>(x)] == 0)
                continue;

            DirectX::SimpleMath::Color tileColor;
            if (tile == Stage::TILE_WALL)
            {
                tileColor = DirectX::SimpleMath::Color(0.2f, 0.2f, 0.2f, 0.8f);
            }
            else if (tile >= Stage::TILE_STAIRS_N && tile <= Stage::TILE_STAIRS_W)
            {
                tileColor = DirectX::SimpleMath::Color(1.0f, 1.0f, 0.0f, 0.8f);
            }
            else if (tile == Stage::TILE_NONE)
            {
                tileColor = DirectX::SimpleMath::Color(0.8f, 0.8f, 0.8f, 0.6f);
            }
            else
            {
                continue;
            }

            DirectX::SimpleMath::Vector2 pos =
                mapOrigin + DirectX::SimpleMath::Vector2(x * currentMapScale, y * currentMapScale);
            m_spriteBatch->Draw(m_iconTexture.Get(), pos, nullptr, tileColor, 0.0f, tileOrigin, tileScale);
        }
    }

    // プレイヤーのアイコンを描画
    DirectX::SimpleMath::Vector2 playerUIPos = mapOrigin + WorldToMinimapPos(m_playerPos, currentMapScale);
    DirectX::SimpleMath::Vector2 iconOrigin(0.5f, 0.5f);
    DirectX::SimpleMath::Vector2 iconScale(currentIconScale, currentIconScale);
    m_spriteBatch->Draw(m_iconTexture.Get(), playerUIPos, nullptr, DirectX::Colors::Cyan, 0.0f, iconOrigin, iconScale);

    // 敵のアイコンを描画
    for (const auto& enemyPos : m_enemyPositions)
    {
        if (m_currentStage->GetFloorIndex(enemyPos.y) == m_currentFloorIdx)
        {
            DirectX::SimpleMath::Vector2 enemyUIPos = mapOrigin + WorldToMinimapPos(enemyPos, currentMapScale);
            m_spriteBatch->Draw(m_iconTexture.Get(), enemyUIPos, nullptr, DirectX::Colors::Red, 0.0f, iconOrigin,
                                iconScale);
        }
    }

    m_spriteBatch->End();
}