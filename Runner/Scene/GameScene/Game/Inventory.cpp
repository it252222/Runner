#include "pch.h"
#include "Inventory.h"
#include "InputManager.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <cmath>
#include <utility>

namespace
{
    // リソース
    constexpr const wchar_t* FONT_PATH = L"Resources/font/Lubrifont_18.spritefont"; // UI用フォント

    // テキスト色
    const DirectX::SimpleMath::Color TEXT_COLOR_WHITE(1.f, 1.f, 1.f, 1.f);          // 通常の文字色
    const DirectX::SimpleMath::Color TEXT_COLOR_PRICE(1.f, 0.8f, 0.2f, 1.f);        // 価格の文字色
    const DirectX::SimpleMath::Color TEXT_COLOR_DESCRIPTION(0.8f, 0.8f, 0.8f, 1.f); // 説明文の文字色
    const DirectX::SimpleMath::Color TEXT_COLOR_HINT(0.5f, 0.5f, 0.5f, 1.f);        // 操作ヒントの文字色
}

Inventory::Inventory()
{
    Clear();
}

/**
 * @brief インベントリの初期化。UI用テクスチャとフォントを読み込みます。
 * @param context ゲーム全体の共有データ
 */
void Inventory::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(deviceContext);

    // 矩形描画に使う共有の単色白テクスチャを取得する
    m_whiteTexture = ResourceManager::GetInstance().GetWhiteTexture(device);

    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(device, FONT_PATH);
}

/**
 * @brief インベントリの更新
 *
 * @param context ゲーム全体の共有データ
 */
void Inventory::Update(GameContext& context)
{
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    auto& inputManager = InputManager::GetInstance();
    auto mouseState = inputManager.GetMouseState();
    auto kbState = inputManager.GetKeyboardState();
    bool isLeftPressed = mouseState.leftButton;
    bool isRightPressed = mouseState.rightButton;

    // ウィンドウ座標のマウス位置を描画解像度の座標へ変換する
    float mouseX = 0.0f;
    float mouseY = 0.0f;
    ConvertToScreenSpace(context, mouseState.x, mouseState.y, mouseX, mouseY);

    // マウスが乗っているマスの座標を求める
    int hoverGridX = static_cast<int>(std::floor((mouseX - m_uiOrigin.x) / (SLOT_SIZE + PADDING)));
    int hoverGridY = static_cast<int>(std::floor((mouseY - m_uiOrigin.y) / (SLOT_SIZE + PADDING)));
    bool isHoverInGrid =
        hoverGridX >= 0 && hoverGridX < INVENTORY_WIDTH && hoverGridY >= 0 && hoverGridY < INVENTORY_HEIGHT;

    m_hoveredItem = nullptr;

    // 詳細画面表示中の処理。インベントリ操作をロックし、モデルを回転させる。
    if (m_showInspectView)
    {
        m_inspectRotationY += ROTATION_SPEED * dt;

        if (isRightPressed && !m_prevRightButtonState)
        {
            m_showInspectView = false;
            m_inspectItem = nullptr;
        }
    }
    // コンテキストメニュー表示中の処理
    else if (m_showContextMenu)
    {
        if (isLeftPressed && !m_prevLeftButtonState)
        {
            if (mouseX >= m_contextMenuPos.x && mouseX <= m_contextMenuPos.x + CONTEXT_MENU_WIDTH)
            {
                if (mouseY >= m_contextMenuPos.y && mouseY <= m_contextMenuPos.y + MENU_ITEM_HEIGHT)
                {
                    // Inspectを選択
                    m_showInspectView = true;
                    m_inspectItem = m_contextMenuItem;
                    m_inspectRotationY = 0.0f;
                    m_showContextMenu = false;
                }
                else if (mouseY > m_contextMenuPos.y + MENU_ITEM_HEIGHT &&
                         mouseY <= m_contextMenuPos.y + CONTEXT_MENU_HEIGHT)
                {
                    // Drop Itemを選択
                    int startX, startY;
                    if (FindItemPosition(m_contextMenuItem, startX, startY))
                    {
                        auto droppedItem = TakeItem(startX, startY, startX, startY);
                        if (droppedItem)
                            m_droppedItems.push_back(std::move(droppedItem));
                    }
                    m_showContextMenu = false;
                }
                else
                {
                    m_showContextMenu = false;
                }
            }
            else
            {
                // メニューの外をクリックしたら閉じる
                m_showContextMenu = false;
            }
        }
        else if (isRightPressed && !m_prevRightButtonState)
        {
            m_showContextMenu = false;
        }
    }
    // 通常のインベントリ操作
    else
    {
        if (isHoverInGrid)
        {
            m_hoveredItem = GetItemAt(hoverGridX, hoverGridY);
            m_hoverPos = {mouseX, mouseY};
        }

        if (isLeftPressed && !m_prevLeftButtonState)
        {
            // 左クリックを押した瞬間
            if (!m_draggingItem && isHoverInGrid)
            {
                // アイテムを掴む
                int itemStartX, itemStartY;
                m_draggingItem = TakeItem(hoverGridX, hoverGridY, itemStartX, itemStartY);
                if (m_draggingItem)
                {
                    m_dragOffsetGridX = hoverGridX - itemStartX;
                    m_dragOffsetGridY = hoverGridY - itemStartY;
                    m_originalStartX = itemStartX;
                    m_originalStartY = itemStartY;
                }
            }
        }
        else if (!isLeftPressed && m_prevLeftButtonState)
        {
            // 左クリックを離した瞬間：掴んでいたアイテムを置く。置けなければ元の場所へ戻す
            if (m_draggingItem)
            {
                int targetStartX = hoverGridX - m_dragOffsetGridX;
                int targetStartY = hoverGridY - m_dragOffsetGridY;

                if (!PlaceItem(m_draggingItem, targetStartX, targetStartY))
                    PlaceItem(m_draggingItem, m_originalStartX, m_originalStartY);
                m_draggingItem = nullptr;
            }
        }
        else if (isRightPressed && !m_prevRightButtonState)
        {
            // 右クリック：アイテムの上ならコンテキストメニューを開く
            if (m_hoveredItem && !m_draggingItem)
            {
                m_showContextMenu = true;
                m_contextMenuPos = {mouseX, mouseY};
                m_contextMenuItem = m_hoveredItem;
            }
        }

        // ドラッグ中にRキーでアイテムを90度回転させる
        if (m_draggingItem && kbState.R && !m_prevRKeyState)
        {
            // 回転に合わせて、掴んでいるマスの相対位置も回転させる
            int oldHeight = m_draggingItem->GetHeight();
            int oldOffsetX = m_dragOffsetGridX;
            int oldOffsetY = m_dragOffsetGridY;
            m_draggingItem->Rotate();
            m_dragOffsetGridX = oldHeight - 1 - oldOffsetY;
            m_dragOffsetGridY = oldOffsetX;
        }
    }

    m_prevLeftButtonState = isLeftPressed;
    m_prevRightButtonState = isRightPressed;
    m_prevRKeyState = kbState.R;
}

/**
 * @brief インベントリの描画処理。背景の暗転、マス目、3Dアイコン、UI要素の順でレイヤーを分けて描画する
 *
 * @param context ゲーム全体の共有データ
 */
void Inventory::Draw(GameContext& context)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    auto size = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(size.right - size.left);
    float screenH = static_cast<float>(size.bottom - size.top);
    if (screenW <= 0.0f || screenH <= 0.0f)
        return;

    const float cellStep = SLOT_SIZE + PADDING;
    const UiRect inspectRect = GetInspectRect(screenW, screenH);

    // ドラッグ中アイテムのマウス座標を事前に1度だけ変換
    float dragMouseX = 0.0f;
    float dragMouseY = 0.0f;
    if (m_draggingItem)
    {
        auto mouseState = InputManager::GetInstance().GetMouseState();
        ConvertToScreenSpace(context, mouseState.x, mouseState.y, dragMouseX, dragMouseY);
    }

    // 背景の暗転および最背面のマス目・ドラッグプレビューを一括描画
    m_spriteBatch->Begin();
    DrawRect(0.0f, 0.0f, screenW, screenH, DirectX::SimpleMath::Color(0.0f, 0.0f, 0.0f, BG_DARKEN_ALPHA));

    float bgWidth = INVENTORY_WIDTH * cellStep + PADDING;
    float bgHeight = INVENTORY_HEIGHT * cellStep + PADDING;
    DrawRect(m_uiOrigin.x - PADDING, m_uiOrigin.y - PADDING, bgWidth, bgHeight,
             DirectX::SimpleMath::Color(0.5f, 0.5f, 0.5f, GRID_BG_ALPHA));

    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
    {
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
        {
            float posX = m_uiOrigin.x + x * cellStep;
            float posY = m_uiOrigin.y + y * cellStep;
            if (GetItemAt(x, y))
                DrawRect(posX, posY, SLOT_SIZE, SLOT_SIZE,
                         DirectX::SimpleMath::Color(0.0f, 1.0f, 1.0f, SLOT_FILLED_ALPHA));
            else
                DrawRect(posX, posY, SLOT_SIZE, SLOT_SIZE,
                         DirectX::SimpleMath::Color(0.8f, 0.8f, 0.8f, SLOT_EMPTY_ALPHA));
        }
    }

    // ドラッグ中アイテムのプレビュー
    if (m_draggingItem)
    {
        const auto& shape = m_draggingItem->GetShape();
        float itemTopLeftX = dragMouseX - (m_dragOffsetGridX * cellStep) - (SLOT_SIZE / 2.0f);
        float itemTopLeftY = dragMouseY - (m_dragOffsetGridY * cellStep) - (SLOT_SIZE / 2.0f);

        for (int y = 0; y < m_draggingItem->GetHeight(); ++y)
            for (int x = 0; x < m_draggingItem->GetWidth(); ++x)
                if (shape[y][x])
                    DrawRect(itemTopLeftX + x * cellStep, itemTopLeftY + y * cellStep, SLOT_SIZE, SLOT_SIZE,
                             DirectX::SimpleMath::Color(1.0f, 0.6f, 0.0f, DRAG_PREVIEW_ALPHA));
    }
    m_spriteBatch->End();

    // 画面ピクセル座標をそのまま使う正射影
    DirectX::SimpleMath::Matrix proj = DirectX::SimpleMath::Matrix::CreateOrthographicOffCenter(
        0.0f, screenW, screenH, 0.0f, ORTHO_NEAR_Z, ORTHO_FAR_Z);
    DirectX::SimpleMath::Matrix view = DirectX::SimpleMath::Matrix::Identity;

    // 3Dアイコンが存在する場合のみ深度クリアと3D描画を行う
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> dsv;
    if (!m_items.empty() || m_draggingItem)
    {
        // 3Dモデルがマス目の裏に隠れないよう、深度バッファをクリアする
        deviceContext->OMGetRenderTargets(0, nullptr, dsv.GetAddressOf());
        if (dsv)
            deviceContext->ClearDepthStencilView(dsv.Get(), D3D11_CLEAR_DEPTH, DEPTH_CLEAR_VALUE, 0);

        deviceContext->OMSetDepthStencilState(context.commonStates.DepthDefault(), 0);
        deviceContext->RSSetState(context.commonStates.CullCounterClockwise());

        for (auto& placedItem : m_items)
        {
            int startX = INVALID_GRID_POS, startY = INVALID_GRID_POS;
            if (FindItemPosition(placedItem, startX, startY))
            {
                float posX = m_uiOrigin.x + startX * cellStep + (placedItem->GetWidth() * SLOT_SIZE) / 2.0f;
                float posY =
                    m_uiOrigin.y + startY * cellStep + (placedItem->GetHeight() * SLOT_SIZE) / ICON_Y_ANCHOR_DIVISOR;
                placedItem->DrawIcon(deviceContext, context.commonStates, view, proj,
                                     DirectX::SimpleMath::Vector3(posX, posY, 0.0f));
            }
        }

        // ドラッグ中アイテムのアイコン
        if (m_draggingItem)
        {
            float itemCenterX =
                dragMouseX + ((m_draggingItem->GetWidth() / 2.0f) - m_dragOffsetGridX - 0.5f) * cellStep;
            float itemCenterY =
                dragMouseY + ((m_draggingItem->GetHeight() / 2.0f) - m_dragOffsetGridY - 0.5f) * cellStep;
            m_draggingItem->DrawIcon(deviceContext, context.commonStates, view, proj,
                                     DirectX::SimpleMath::Vector3(itemCenterX, itemCenterY, 0.0f));
        }
    }

    // 詳細画面の背景パネルと3Dモデル
    if (m_showInspectView && m_inspectItem)
    {
        deviceContext->OMSetDepthStencilState(context.commonStates.DepthNone(), 0);
        m_spriteBatch->Begin();
        DrawRect(inspectRect.x, inspectRect.y, inspectRect.w, inspectRect.h,
                 DirectX::SimpleMath::Color(0.2f, 0.3f, 0.3f, INSPECT_FRAME_ALPHA));
        DrawRect(inspectRect.x + INSPECT_PANEL_MARGIN, inspectRect.y + INSPECT_PANEL_MARGIN,
                 inspectRect.w - (INSPECT_PANEL_MARGIN * 2.0f), inspectRect.h - (INSPECT_PANEL_MARGIN * 2.0f),
                 DirectX::SimpleMath::Color(0.0f, 0.0f, 0.0f, INSPECT_BG_ALPHA));
        m_spriteBatch->End();

        deviceContext->OMSetDepthStencilState(context.commonStates.DepthDefault(), 0);
        if (!dsv)
            deviceContext->OMGetRenderTargets(0, nullptr, dsv.GetAddressOf());
        if (dsv)
            deviceContext->ClearDepthStencilView(dsv.Get(), D3D11_CLEAR_DEPTH, DEPTH_CLEAR_VALUE, 0);

        float modelX = inspectRect.x + inspectRect.w * INSPECT_MODEL_X_RATIO;
        float modelY = inspectRect.y + inspectRect.h * INSPECT_MODEL_Y_RATIO;

        m_inspectItem->DrawInspect(deviceContext, context.commonStates, view, proj,
                                   DirectX::SimpleMath::Vector3(modelX, modelY, 0.0f));
    }

    // 最前面の描画
    deviceContext->OMSetDepthStencilState(context.commonStates.DepthNone(), 0);
    m_spriteBatch->Begin();

    // 詳細画面のテキスト描画
    if (m_showInspectView && m_inspectItem && m_textRenderer)
    {
        // アイテム名
        const std::string& name = m_inspectItem->GetName();
        std::wstring wname(name.begin(), name.end());
        RECT nameRect = {(LONG)inspectRect.x, (LONG)(inspectRect.y + INSPECT_NAME_OFFSET_Y),
                         (LONG)(inspectRect.x + inspectRect.w),
                         (LONG)(inspectRect.y + INSPECT_NAME_OFFSET_Y + INSPECT_NAME_HEIGHT)};
        m_textRenderer->DrawStringInRect(m_spriteBatch.get(), wname.c_str(), nameRect, TEXT_COLOR_WHITE,
                                         TextAlignment::Center, TEXT_SCALE_INSPECT_NAME);

        // 価格
        std::wstring wprice = L"Value: " + std::to_wstring(m_inspectItem->GetValue()) + L" G";
        float priceTop = inspectRect.y + inspectRect.h - INSPECT_PRICE_OFFSET_BOTTOM;
        RECT priceRect = {(LONG)inspectRect.x, (LONG)priceTop, (LONG)(inspectRect.x + inspectRect.w),
                          (LONG)(priceTop + INSPECT_PRICE_HEIGHT)};
        m_textRenderer->DrawStringInRect(m_spriteBatch.get(), wprice.c_str(), priceRect, TEXT_COLOR_PRICE,
                                         TextAlignment::Center, TEXT_SCALE_INSPECT_PRICE);

        // 説明文
        std::wstring wdesc = m_inspectItem->GetDescription();
        m_textRenderer->DrawString(m_spriteBatch.get(), wdesc.c_str(),
                                   DirectX::SimpleMath::Vector2(inspectRect.x + INSPECT_TEXT_MARGIN_X,
                                                                inspectRect.y + inspectRect.h * INSPECT_DESC_Y_RATIO),
                                   TEXT_COLOR_DESCRIPTION, TextAlignment::Left, TEXT_SCALE_INSPECT_DESC);

        // 操作ヒント
        m_textRenderer->DrawString(
            m_spriteBatch.get(), L"Right Click to Close",
            DirectX::SimpleMath::Vector2(inspectRect.x + INSPECT_TEXT_MARGIN_X,
                                         inspectRect.y + inspectRect.h - INSPECT_HINT_OFFSET_BOTTOM),
            TEXT_COLOR_HINT, TextAlignment::Left, TEXT_SCALE_INSPECT_HINT);
    }

    // ツールチップ
    if (m_hoveredItem && !m_draggingItem && !m_showContextMenu && !m_showInspectView)
    {
        float tX = m_hoverPos.x + TOOLTIP_OFFSET_X;
        float tY = m_hoverPos.y + TOOLTIP_OFFSET_Y;
        DrawRect(tX, tY, TOOLTIP_WIDTH, TOOLTIP_HEIGHT, DirectX::SimpleMath::Color(0.0f, 0.0f, 0.0f, TOOLTIP_BG_ALPHA));
        if (m_textRenderer)
        {
            const std::string& name = m_hoveredItem->GetName();
            std::wstring wname(name.begin(), name.end());
            RECT textRect = {(LONG)(tX + TEXT_PADDING_X), (LONG)tY, (LONG)(tX + TOOLTIP_WIDTH),
                             (LONG)(tY + TOOLTIP_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), wname.c_str(), textRect, TEXT_COLOR_WHITE,
                                             TextAlignment::Left, TEXT_SCALE_TOOLTIP);
        }
    }

    // コンテキストメニュー
    if (m_showContextMenu)
    {
        float mX = m_contextMenuPos.x;
        float mY = m_contextMenuPos.y;
        const float innerWidth = CONTEXT_MENU_WIDTH - (MENU_INNER_OFFSET * 2.0f);
        const float innerHeight = MENU_ITEM_HEIGHT - (MENU_INNER_OFFSET * 2.0f);

        // 外枠,Inspect,Drop Item項目の順に重ねて描画する
        DrawRect(mX, mY, CONTEXT_MENU_WIDTH, CONTEXT_MENU_HEIGHT,
                 DirectX::SimpleMath::Color(0.5f, 0.0f, 0.0f, CONTEXT_MENU_ALPHA));
        DrawRect(mX + MENU_INNER_OFFSET, mY + MENU_INNER_OFFSET, innerWidth, innerHeight,
                 DirectX::SimpleMath::Color(0.0f, 0.5f, 0.5f, CONTEXT_MENU_ALPHA));
        DrawRect(mX + MENU_INNER_OFFSET, mY + MENU_ITEM_HEIGHT + MENU_INNER_OFFSET, innerWidth, innerHeight,
                 DirectX::SimpleMath::Color(0.5f, 0.0f, 0.0f, CONTEXT_MENU_ALPHA));

        if (m_textRenderer)
        {
            RECT textRectInspect = {(LONG)(mX + TEXT_PADDING_X), (LONG)mY, (LONG)(mX + CONTEXT_MENU_WIDTH),
                                    (LONG)(mY + MENU_ITEM_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), L"Inspect", textRectInspect, TEXT_COLOR_WHITE,
                                             TextAlignment::Left, TEXT_SCALE_MENU);

            RECT textRectDrop = {(LONG)(mX + TEXT_PADDING_X), (LONG)(mY + MENU_ITEM_HEIGHT),
                                 (LONG)(mX + CONTEXT_MENU_WIDTH), (LONG)(mY + CONTEXT_MENU_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), L"Drop Item", textRectDrop, TEXT_COLOR_WHITE,
                                             TextAlignment::Left, TEXT_SCALE_MENU);
        }
    }

    m_spriteBatch->End();
    deviceContext->OMSetDepthStencilState(context.commonStates.DepthDefault(), 0);
}

/**
 * @brief 指定した座標に四角形を描画する
 *
 * @param x 左上のX座標
 * @param y 左上のY座標
 * @param width 矩形の幅
 * @param height 矩形の高さ
 *
 * @param color 描画色
 */
void Inventory::DrawRect(float x, float y, float width, float height, DirectX::FXMVECTOR color)
{
    RECT rect;
    rect.left = static_cast<LONG>(x);
    rect.top = static_cast<LONG>(y);
    rect.right = static_cast<LONG>(x + width);
    rect.bottom = static_cast<LONG>(y + height);
    m_spriteBatch->Draw(m_whiteTexture.Get(), rect, color);
}

/**
 * @brief ウィンドウ座標のマウス位置を、描画解像度の座標へ変換する
 *
 * @param context ゲーム全体の共有データ
 * @param rawX ウィンドウ（クライアント領域）上のマウスX座標
 * @param rawY ウィンドウ（クライアント領域）上のマウスY座標
 * @param outX 変換後のX座標
 * @param outY 変換後のY座標
 */
void Inventory::ConvertToScreenSpace(GameContext& context, int rawX, int rawY, float& outX, float& outY) const
{
    HWND hwnd = context.deviceResources.GetWindow();
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);

    float clientW = static_cast<float>(clientRect.right - clientRect.left);
    float clientH = static_cast<float>(clientRect.bottom - clientRect.top);
    if (clientW <= 0.0f || clientH <= 0.0f)
    {
        outX = static_cast<float>(rawX);
        outY = static_cast<float>(rawY);
        return;
    }

    auto size = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(size.right - size.left);
    float screenH = static_cast<float>(size.bottom - size.top);

    outX = static_cast<float>(rawX) * (screenW / clientW);
    outY = static_cast<float>(rawY) * (screenH / clientH);
}

/**
 * @brief 詳細画面のパネル矩形の算出
 *
 * @param screenW 描画解像度の幅
 * @param screenH 描画解像度の高さ
 *
 * @return 詳細パネルの矩形
 */
Inventory::UiRect Inventory::GetInspectRect(float screenW, float screenH) const
{
    return {screenW * INSPECT_VIEW_X_RATIO, screenH * INSPECT_VIEW_Y_RATIO, screenW * INSPECT_VIEW_W_RATIO,
            screenH * INSPECT_VIEW_H_RATIO};
}

/**
 * @brief 捨てられたアイテムのリストを取得し、内部のリストをクリアします。
 * @return 捨てられたアイテムのリスト
 */
std::vector<std::shared_ptr<Item>> Inventory::GetAndClearDroppedItems()
{
    std::vector<std::shared_ptr<Item>> dropped;
    dropped.swap(m_droppedItems);
    return dropped;
}

/**
 * @brief インベントリの中身を全て空にします。
 */
void Inventory::Clear()
{
    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
            m_grid[y][x] = nullptr;
    m_items.clear();
    m_droppedItems.clear();
}

/**
 * @brief インベントリ内の全アイテムの合計価値を計算します。
 * @return 合計価値
 */
int Inventory::GetTotalValue() const
{
    int total = 0;
    for (const auto& item : m_items)
        total += item->GetValue();
    return total;
}

/**
 * @brief アイテムが指定した座標に配置可能かを判定する
 *
 * @param item 配置するアイテム
 * @param startX 配置する左上のグリッドX座標
 * @param startY 配置する左上のグリッドY座標
 *
 * @return 範囲内かつ他のアイテムと重ならない場合は true
 */
bool Inventory::CanPlaceItem(const Item* item, int startX, int startY) const
{
    if (!item)
        return false;
    const auto& shape = item->GetShape();
    for (int y = 0; y < item->GetHeight(); ++y)
    {
        for (int x = 0; x < item->GetWidth(); ++x)
        {
            if (shape[y][x])
            {
                int gridX = startX + x;
                int gridY = startY + y;
                if (gridX < 0 || gridX >= INVENTORY_WIDTH || gridY < 0 || gridY >= INVENTORY_HEIGHT)
                    return false;
                if (m_grid[gridY][gridX] != nullptr)
                    return false;
            }
        }
    }
    return true;
}

/**
 * @brief アイテムを指定した座標に配置する
 *
 * @param item 配置するアイテム
 * @param startX 配置する左上のグリッドX座標
 * @param startY 配置する左上のグリッドY座標
 *
 * @return 配置に成功したら true
 */
bool Inventory::PlaceItem(std::shared_ptr<Item> item, int startX, int startY)
{
    if (!CanPlaceItem(item.get(), startX, startY))
        return false;
    const auto& shape = item->GetShape();
    for (int y = 0; y < item->GetHeight(); ++y)
        for (int x = 0; x < item->GetWidth(); ++x)
            if (shape[y][x])
                m_grid[startY + y][startX + x] = item;
    m_items.push_back(std::move(item));
    return true;
}

/**
 * @brief アイテムを空いている場所に自動で配置する
 *
 * @param item 配置するアイテム
 *
 * @return 配置できる場所が見つかり、配置に成功したら true
 */
bool Inventory::AutoAddItem(std::shared_ptr<Item> item)
{
    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
            if (PlaceItem(item, x, y))
                return true;
    return false;
}

/**
 * @brief 指定した名前のアイテムをインベントリから1つ探して削除
 *
 * @param name 削除するアイテムの名前
 *
 * @return 該当アイテムが見つかり削除できたら true
 */
bool Inventory::RemoveItemByName(const std::string& name)
{
    for (auto it = m_items.begin(); it != m_items.end(); ++it)
    {
        if ((*it)->GetName() == name)
        {
            int startX, startY;
            if (FindItemPosition(*it, startX, startY))
            {
                // グリッド上の配置もクリアする
                for (int y = 0; y < (*it)->GetHeight(); ++y)
                {
                    for (int x = 0; x < (*it)->GetWidth(); ++x)
                    {
                        m_grid[startY + y][startX + x] = nullptr;
                    }
                }
            }
            m_items.erase(it);
            return true;
        }
    }
    return false;
}

/**
 * @brief 指定した座標にあるアイテムを取り出す
 *
 * @param gridX 取り出すマスのX座標
 * @param gridY 取り出すマスのY座標
 * @param outStartX 取り出したアイテムの左上X座標
 * @param outStartY 取り出したアイテムの左上Y座標
 *
 * @return 取り出したアイテム。範囲外または空のマスなら nullptr
 */
std::shared_ptr<Item> Inventory::TakeItem(int gridX, int gridY, int& outStartX, int& outStartY)
{
    if (gridX < 0 || gridX >= INVENTORY_WIDTH || gridY < 0 || gridY >= INVENTORY_HEIGHT)
        return nullptr;
    std::shared_ptr<Item> targetItem = m_grid[gridY][gridX];
    if (!targetItem)
        return nullptr;

    if (FindItemPosition(targetItem, outStartX, outStartY))
    {
        // グリッド上の全マスから該当アイテムを取り除く
        for (int y = 0; y < INVENTORY_HEIGHT; ++y)
            for (int x = 0; x < INVENTORY_WIDTH; ++x)
                if (m_grid[y][x] == targetItem)
                    m_grid[y][x] = nullptr;

        // 所持アイテムリストからも取り除く
        for (auto it = m_items.begin(); it != m_items.end(); ++it)
        {
            if (*it == targetItem)
            {
                m_items.erase(it);
                break;
            }
        }
    }
    return targetItem;
}

/**
 * @brief アイテムの左上の座標を検索します。
 *
 * @param item 検索するアイテム
 * @param outX 見つかった左上X座標
 * @param outY 見つかった左上Y座標
 *
 * @return 見つかったら true
 */
bool Inventory::FindItemPosition(std::shared_ptr<Item> item, int& outX, int& outY) const
{
    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
    {
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
        {
            if (m_grid[y][x] == item)
            {
                outX = x;
                outY = y;
                return true;
            }
        }
    }
    return false;
}