#include "pch.h"
#include "Inventory.h"
#include "InputManager.h"
#include <Mouse.h>
#include <cmath>

using namespace DirectX;
using namespace DirectX::SimpleMath;

/**
 * @brief インベントリのコンストラクタ。内部グリッドを初期化します。
 */
Inventory::Inventory()
{
    Clear();
}

/**
 * @brief インベントリの初期化。UI用テクスチャとフォントを読み込みます。
 */
void Inventory::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<SpriteBatch>(deviceContext);

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = 1;
    desc.Height = 1;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    uint32_t color = 0xFFFFFFFF;
    D3D11_SUBRESOURCE_DATA initData = {&color, sizeof(uint32_t), 0};

    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    device->CreateTexture2D(&desc, &initData, texture.GetAddressOf());
    device->CreateShaderResourceView(texture.Get(), nullptr, m_whiteTexture.GetAddressOf());

    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(device, L"Resources/font/Lubrifont_18.spritefont");
}

/**
 * @brief
 * インベントリの更新。マウス操作によるアイテムのドラッグ、コンテキストメニューの選択処理、詳細画面の制御などを行います。
 */
void Inventory::Update(GameContext& context)
{
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    auto mouseState = InputManager::GetInstance().GetMouseState();
    auto kbState = InputManager::GetInstance().GetKeyboardState();
    bool isLeftPressed = mouseState.leftButton;
    bool isRightPressed = mouseState.rightButton;

    HWND hwnd = context.deviceResources.GetWindow();
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);

    float clientW = static_cast<float>(clientRect.right - clientRect.left);
    float clientH = static_cast<float>(clientRect.bottom - clientRect.top);
    auto size = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(size.right - size.left);
    float screenH = static_cast<float>(size.bottom - size.top);

    float mouseX = static_cast<float>(mouseState.x) * (screenW / clientW);
    float mouseY = static_cast<float>(mouseState.y) * (screenH / clientH);

    int hoverGridX = static_cast<int>(std::floor((mouseX - m_uiOrigin.x) / (SLOT_SIZE + PADDING)));
    int hoverGridY = static_cast<int>(std::floor((mouseY - m_uiOrigin.y) / (SLOT_SIZE + PADDING)));

    m_hoveredItem = nullptr;

    // 詳細画面(Inspect)表示中の処理。インベントリ操作をロックし、モデルを回転させる。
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
                    m_showInspectView = true;
                    m_inspectItem = m_contextMenuItem;
                    m_inspectRotationY = 0.0f;
                    m_showContextMenu = false;
                }
                else if (mouseY > m_contextMenuPos.y + MENU_ITEM_HEIGHT &&
                         mouseY <= m_contextMenuPos.y + CONTEXT_MENU_HEIGHT)
                {
                    int startX, startY;
                    if (FindItemPosition(m_contextMenuItem, startX, startY))
                    {
                        auto droppedItem = TakeItem(startX, startY, startX, startY);
                        if (droppedItem)
                            m_droppedItems.push_back(droppedItem);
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
        if (hoverGridX >= 0 && hoverGridX < INVENTORY_WIDTH && hoverGridY >= 0 && hoverGridY < INVENTORY_HEIGHT)
        {
            m_hoveredItem = GetItemAt(hoverGridX, hoverGridY);
            m_hoverPos = {mouseX, mouseY};
        }

        if (isLeftPressed && !m_prevLeftButtonState)
        {
            if (!m_draggingItem)
            {
                if (hoverGridX >= 0 && hoverGridX < INVENTORY_WIDTH && hoverGridY >= 0 && hoverGridY < INVENTORY_HEIGHT)
                {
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
        }
        else if (!isLeftPressed && m_prevLeftButtonState)
        {
            if (m_draggingItem)
            {
                int targetStartX = hoverGridX - m_dragOffsetGridX;
                int targetStartY = hoverGridY - m_dragOffsetGridY;

                if (PlaceItem(m_draggingItem, targetStartX, targetStartY))
                    m_draggingItem = nullptr;
                else
                {
                    PlaceItem(m_draggingItem, m_originalStartX, m_originalStartY);
                    m_draggingItem = nullptr;
                }
            }
        }
        else if (isRightPressed && !m_prevRightButtonState)
        {
            if (m_hoveredItem && !m_draggingItem)
            {
                m_showContextMenu = true;
                m_contextMenuPos = {mouseX, mouseY};
                m_contextMenuItem = m_hoveredItem;
            }
        }

        if (m_draggingItem && kbState.R && !m_prevRKeyState)
        {
            int oldHeight = m_draggingItem->GetHeight();
            m_draggingItem->Rotate();
            m_dragOffsetGridX = oldHeight - 1 - m_dragOffsetGridY;
            m_dragOffsetGridY = m_dragOffsetGridX;
        }
    }

    m_prevLeftButtonState = isLeftPressed;
    m_prevRightButtonState = isRightPressed;
    m_prevRKeyState = kbState.R;
}

/**
 * @brief インベントリの描画処理。背景の暗転、マス目、3Dアイコン、UI要素の順でレイヤーを分けて描画します。
 */
void Inventory::Draw(GameContext& context)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    auto size = context.deviceResources.GetOutputSize();
    float screenW = float(size.right - size.left);
    float screenH = float(size.bottom - size.top);

    // ==========================================
    // 0. 背景を暗くする (全画面矩形)
    // ==========================================
    m_spriteBatch->Begin();
    DrawRect(0.0f, 0.0f, screenW, screenH, Colors::Black * BG_DARKEN_ALPHA);
    m_spriteBatch->End();

    // ==========================================
    // 1. 最背面の描画 (インベントリのマス目)
    // ==========================================
    m_spriteBatch->Begin();
    float bgWidth = INVENTORY_WIDTH * (SLOT_SIZE + PADDING) + PADDING;
    float bgHeight = INVENTORY_HEIGHT * (SLOT_SIZE + PADDING) + PADDING;
    DrawRect(m_uiOrigin.x - PADDING, m_uiOrigin.y - PADDING, bgWidth, bgHeight, Colors::DarkSlateGray * 0.8f);

    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
    {
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
        {
            float posX = m_uiOrigin.x + x * (SLOT_SIZE + PADDING);
            float posY = m_uiOrigin.y + y * (SLOT_SIZE + PADDING);
            auto item = GetItemAt(x, y);
            if (item)
                DrawRect(posX, posY, SLOT_SIZE, SLOT_SIZE, Colors::Teal * 0.3f);
            else
                DrawRect(posX, posY, SLOT_SIZE, SLOT_SIZE, Colors::Gray * 0.3f);
        }
    }

    if (m_draggingItem)
    {
        auto mouseState = Mouse::Get().GetState();
        HWND hwnd = context.deviceResources.GetWindow();
        RECT clientRect;
        GetClientRect(hwnd, &clientRect);
        float clientW = static_cast<float>(clientRect.right - clientRect.left);
        float clientH = static_cast<float>(clientRect.bottom - clientRect.top);
        float mouseX = static_cast<float>(mouseState.x) * (screenW / clientW);
        float mouseY = static_cast<float>(mouseState.y) * (screenH / clientH);

        const auto& shape = m_draggingItem->GetShape();
        float itemTopLeftX = mouseX - (m_dragOffsetGridX * (SLOT_SIZE + PADDING)) - (SLOT_SIZE / 2.0f);
        float itemTopLeftY = mouseY - (m_dragOffsetGridY * (SLOT_SIZE + PADDING)) - (SLOT_SIZE / 2.0f);

        for (int y = 0; y < m_draggingItem->GetHeight(); ++y)
            for (int x = 0; x < m_draggingItem->GetWidth(); ++x)
                if (shape[y][x])
                    DrawRect(itemTopLeftX + x * (SLOT_SIZE + PADDING), itemTopLeftY + y * (SLOT_SIZE + PADDING),
                             SLOT_SIZE, SLOT_SIZE, Colors::Orange * 0.4f);
    }
    m_spriteBatch->End();

    // ==========================================
    // 2. 中間の描画 (インベントリ上の3Dアイコン)
    // ==========================================
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> dsv;
    deviceContext->OMGetRenderTargets(0, nullptr, dsv.GetAddressOf());
    if (dsv)
        deviceContext->ClearDepthStencilView(dsv.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

    deviceContext->OMSetDepthStencilState(context.commonStates.DepthDefault(), 0);
    deviceContext->RSSetState(context.commonStates.CullCounterClockwise());

    SimpleMath::Matrix proj =
        SimpleMath::Matrix::CreateOrthographicOffCenter(0.0f, screenW, screenH, 0.0f, -1000.0f, 1000.0f);
    SimpleMath::Matrix view = SimpleMath::Matrix::Identity;

    for (auto& placedItem : m_items)
    {
        int startX = -1, startY = -1;
        if (FindItemPosition(placedItem, startX, startY))
        {
            float posX = m_uiOrigin.x + startX * (SLOT_SIZE + PADDING) + (placedItem->GetWidth() * SLOT_SIZE) / 2.0f;
            float posY = m_uiOrigin.y + startY * (SLOT_SIZE + PADDING) + (placedItem->GetHeight() * SLOT_SIZE) / 1.5f;
            placedItem->DrawIcon(deviceContext, context.commonStates, view, proj,
                                 SimpleMath::Vector3(posX, posY, 0.0f));
        }
    }

    if (m_draggingItem)
    {
        auto mouseState = Mouse::Get().GetState();
        HWND hwnd = context.deviceResources.GetWindow();
        RECT clientRect;
        GetClientRect(hwnd, &clientRect);
        float mouseX =
            static_cast<float>(mouseState.x) * (screenW / static_cast<float>(clientRect.right - clientRect.left));
        float mouseY =
            static_cast<float>(mouseState.y) * (screenH / static_cast<float>(clientRect.bottom - clientRect.top));

        float itemCenterX =
            mouseX + ((m_draggingItem->GetWidth() / 2.0f) - m_dragOffsetGridX - 0.5f) * (SLOT_SIZE + PADDING);
        float itemCenterY =
            mouseY + ((m_draggingItem->GetHeight() / 2.0f) - m_dragOffsetGridY - 0.5f) * (SLOT_SIZE + PADDING);
        m_draggingItem->DrawIcon(deviceContext, context.commonStates, view, proj,
                                 SimpleMath::Vector3(itemCenterX, itemCenterY, 0.0f));
    }

    // ==========================================
    // 3. 詳細画面 (Inspect View) の背景パネル
    // ==========================================
    deviceContext->OMSetDepthStencilState(context.commonStates.DepthNone(), 0);
    m_spriteBatch->Begin();
    if (m_showInspectView && m_inspectItem)
    {
        float inspectX = screenW * INSPECT_VIEW_X_RATIO;
        float inspectY = screenH * INSPECT_VIEW_Y_RATIO;
        float inspectW = screenW * INSPECT_VIEW_W_RATIO;
        float inspectH = screenH * INSPECT_VIEW_H_RATIO;

        DrawRect(inspectX, inspectY, inspectW, inspectH, Colors::DarkSlateGray * 0.9f);
        DrawRect(inspectX + INSPECT_PANEL_MARGIN, inspectY + INSPECT_PANEL_MARGIN,
                 inspectW - (INSPECT_PANEL_MARGIN * 2.0f), inspectH - (INSPECT_PANEL_MARGIN * 2.0f),
                 Colors::Black * 0.8f);
    }
    m_spriteBatch->End();

    // ==========================================
    // 4. 詳細画面 (Inspect View) の3Dモデル
    // ==========================================
    if (m_showInspectView && m_inspectItem)
    {
        deviceContext->OMSetDepthStencilState(context.commonStates.DepthDefault(), 0);
        if (dsv)
            deviceContext->ClearDepthStencilView(dsv.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

        float inspectX = screenW * INSPECT_VIEW_X_RATIO;
        float inspectY = screenH * INSPECT_VIEW_Y_RATIO;
        float inspectW = screenW * INSPECT_VIEW_W_RATIO;
        float inspectH = screenH * INSPECT_VIEW_H_RATIO;

        float modelX = inspectX + inspectW * INSPECT_MODEL_X_RATIO;
        float modelY = inspectY + inspectH * INSPECT_MODEL_Y_RATIO;

        m_inspectItem->DrawInspect(deviceContext, context.commonStates, view, proj,
                                   SimpleMath::Vector3(modelX, modelY, 0.0f), m_inspectRotationY);
    }

    // ==========================================
    // 5. 最前面の描画 (各種UIテキスト、コンテキストメニュー)
    // ==========================================
    deviceContext->OMSetDepthStencilState(context.commonStates.DepthNone(), 0);
    m_spriteBatch->Begin();

    // 詳細画面のテキスト描画
    if (m_showInspectView && m_inspectItem)
    {
        float inspectX = screenW * INSPECT_VIEW_X_RATIO;
        float inspectY = screenH * INSPECT_VIEW_Y_RATIO;
        float inspectW = screenW * INSPECT_VIEW_W_RATIO;
        float inspectH = screenH * INSPECT_VIEW_H_RATIO;

        if (m_textRenderer)
        {
            std::string name = m_inspectItem->GetName();
            std::wstring wname(name.begin(), name.end());
            RECT nameRect = {(LONG)inspectX, (LONG)(inspectY + INSPECT_NAME_OFFSET_Y), (LONG)(inspectX + inspectW),
                             (LONG)(inspectY + INSPECT_NAME_OFFSET_Y + INSPECT_NAME_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), wname.c_str(), nameRect, Color(1.f, 1.f, 1.f, 1.f),
                                             TextAlignment::Center, 1.2f);

            std::wstring wprice = L"Value: " + std::to_wstring(m_inspectItem->GetValue()) + L" G";
            RECT priceRect = {(LONG)inspectX, (LONG)(inspectY + inspectH - INSPECT_PRICE_OFFSET_BOTTOM),
                              (LONG)(inspectX + inspectW),
                              (LONG)(inspectY + inspectH - INSPECT_PRICE_OFFSET_BOTTOM + INSPECT_PRICE_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), wprice.c_str(), priceRect,
                                             Color(1.f, 0.8f, 0.2f, 1.f), TextAlignment::Center, 0.8f);

            std::wstring wdesc = m_inspectItem->GetDescription();
            m_textRenderer->DrawString(
                m_spriteBatch.get(), wdesc.c_str(),
                Vector2(inspectX + INSPECT_TEXT_MARGIN_X, inspectY + inspectH * INSPECT_DESC_Y_RATIO),
                Color(0.8f, 0.8f, 0.8f, 1.f), TextAlignment::Left, 0.6f);

            m_textRenderer->DrawString(
                m_spriteBatch.get(), L"Right Click to Close",
                Vector2(inspectX + INSPECT_TEXT_MARGIN_X, inspectY + inspectH - INSPECT_HINT_OFFSET_BOTTOM),
                Color(0.5f, 0.5f, 0.5f, 1.f), TextAlignment::Left, 0.5f);
        }
    }

    // ツールチップ
    if (m_hoveredItem && !m_draggingItem && !m_showContextMenu && !m_showInspectView)
    {
        float tX = m_hoverPos.x + TOOLTIP_OFFSET_X;
        float tY = m_hoverPos.y + TOOLTIP_OFFSET_Y;
        DrawRect(tX, tY, TOOLTIP_WIDTH, TOOLTIP_HEIGHT, Colors::Black * 0.8f);
        if (m_textRenderer)
        {
            std::string name = m_hoveredItem->GetName();
            std::wstring wname(name.begin(), name.end());
            RECT textRect = {(LONG)(tX + TEXT_PADDING_X), (LONG)tY, (LONG)(tX + TOOLTIP_WIDTH),
                             (LONG)(tY + TOOLTIP_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), wname.c_str(), textRect, Color(1.f, 1.f, 1.f, 1.f),
                                             TextAlignment::Left, 0.6f);
        }
    }

    // コンテキストメニュー
    if (m_showContextMenu)
    {
        float mX = m_contextMenuPos.x;
        float mY = m_contextMenuPos.y;
        DrawRect(mX, mY, CONTEXT_MENU_WIDTH, CONTEXT_MENU_HEIGHT, Colors::DarkRed * 0.9f);

        DrawRect(mX + MENU_INNER_OFFSET, mY + MENU_INNER_OFFSET, CONTEXT_MENU_WIDTH - (MENU_INNER_OFFSET * 2.0f),
                 MENU_ITEM_HEIGHT - (MENU_INNER_OFFSET * 2.0f), Colors::SteelBlue * 0.9f);
        DrawRect(mX + MENU_INNER_OFFSET, mY + MENU_ITEM_HEIGHT + MENU_INNER_OFFSET,
                 CONTEXT_MENU_WIDTH - (MENU_INNER_OFFSET * 2.0f), MENU_ITEM_HEIGHT - (MENU_INNER_OFFSET * 2.0f),
                 Colors::IndianRed * 0.9f);

        if (m_textRenderer)
        {
            RECT textRectInspect = {(LONG)(mX + TEXT_PADDING_X), (LONG)mY, (LONG)(mX + CONTEXT_MENU_WIDTH),
                                    (LONG)(mY + MENU_ITEM_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), L"Inspect", textRectInspect,
                                             Color(1.f, 1.f, 1.f, 1.f), TextAlignment::Left, 0.5f);

            RECT textRectDrop = {(LONG)(mX + TEXT_PADDING_X), (LONG)(mY + MENU_ITEM_HEIGHT),
                                 (LONG)(mX + CONTEXT_MENU_WIDTH), (LONG)(mY + CONTEXT_MENU_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), L"Drop Item", textRectDrop, Color(1.f, 1.f, 1.f, 1.f),
                                             TextAlignment::Left, 0.5f);
        }
    }

    m_spriteBatch->End();
    deviceContext->OMSetDepthStencilState(context.commonStates.DepthDefault(), 0);
}

/**
 * @brief 指定した座標に四角形を描画します。
 */
void Inventory::DrawRect(float x, float y, float width, float height, FXMVECTOR color)
{
    RECT rect;
    rect.left = static_cast<LONG>(x);
    rect.top = static_cast<LONG>(y);
    rect.right = static_cast<LONG>(x + width);
    rect.bottom = static_cast<LONG>(y + height);
    m_spriteBatch->Draw(m_whiteTexture.Get(), rect, color);
}

/**
 * @brief 捨てられたアイテムのリストを取得し、内部のリストをクリアします。
 */
std::vector<std::shared_ptr<Item>> Inventory::GetAndClearDroppedItems()
{
    std::vector<std::shared_ptr<Item>> dropped = m_droppedItems;
    m_droppedItems.clear();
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
 */
int Inventory::GetTotalValue() const
{
    int total = 0;
    for (const auto& item : m_items)
        total += item->GetValue();
    return total;
}

/**
 * @brief アイテムが指定した座標に配置可能かを判定します。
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
 * @brief アイテムを指定した座標に配置します。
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
    m_items.push_back(item);
    return true;
}

/**
 * @brief アイテムを空いている場所に自動で配置します。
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
 * @brief 指定した名前のアイテムをインベントリから1つ探して削除（消費）します。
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
 * @brief 指定した座標にあるアイテムを取り出します。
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
        for (int y = 0; y < INVENTORY_HEIGHT; ++y)
            for (int x = 0; x < INVENTORY_WIDTH; ++x)
                if (m_grid[y][x] == targetItem)
                    m_grid[y][x] = nullptr;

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