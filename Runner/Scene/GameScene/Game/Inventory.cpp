#include "pch.h"
#include "Inventory.h"
#include <Mouse.h>
#include <cmath>

using namespace DirectX;
using namespace DirectX::SimpleMath;

/**
 * @brief インベントリのコンストラクタ。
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
 * @brief インベントリの更新。マウス操作によるアイテムのドラッグやメニュー操作を処理します。
 */
void Inventory::Update(GameContext& context)
{
    (void)context;
    auto mouseState = Mouse::Get().GetState();
    bool isLeftPressed = mouseState.leftButton;
    bool isRightPressed = mouseState.rightButton;
    auto kbState = DirectX::Keyboard::Get().GetState();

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
    if (hoverGridX >= 0 && hoverGridX < INVENTORY_WIDTH && hoverGridY >= 0 && hoverGridY < INVENTORY_HEIGHT)
    {
        m_hoveredItem = GetItemAt(hoverGridX, hoverGridY);
        m_hoverPos = {mouseX, mouseY};
    }

    if (m_showContextMenu)
    {
        if (isLeftPressed && !m_prevLeftButtonState)
        {
            if (mouseX >= m_contextMenuPos.x && mouseX <= m_contextMenuPos.x + CONTEXT_MENU_WIDTH &&
                mouseY >= m_contextMenuPos.y && mouseY <= m_contextMenuPos.y + CONTEXT_MENU_HEIGHT)
            {
                int startX, startY;
                if (FindItemPosition(m_contextMenuItem, startX, startY))
                {
                    auto droppedItem = TakeItem(startX, startY, startX, startY);
                    if (droppedItem)
                    {
                        // ★修正: 取り出したアイテムを「捨てられたリスト」に追加する
                        m_droppedItems.push_back(droppedItem);
                    }
                }
            }
            m_showContextMenu = false;
        }
        else if (isRightPressed && !m_prevRightButtonState)
        {
            m_showContextMenu = false;
        }
    }
    else
    {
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
            int newOffsetX = oldHeight - 1 - m_dragOffsetGridY;
            int newOffsetY = m_dragOffsetGridX;
            m_dragOffsetGridX = newOffsetX;
            m_dragOffsetGridY = newOffsetY;
        }
    }

    m_prevLeftButtonState = isLeftPressed;
    m_prevRightButtonState = isRightPressed;
    m_prevRKeyState = kbState.R;
}

/**
 * @brief インベントリの描画関数。2D背景、3Dアイコン、最前面UIの順で描画します。
 */
void Inventory::Draw(GameContext& context)
{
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
        auto size = context.deviceResources.GetOutputSize();
        float screenW = static_cast<float>(size.right - size.left);
        float screenH = static_cast<float>(size.bottom - size.top);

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
    // 2. 中間の描画 (アイテムの3Dアイコン)
    // ==========================================
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    auto size = context.deviceResources.GetOutputSize();
    float screenW = float(size.right - size.left);
    float screenH = float(size.bottom - size.top);

    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> dsv;
    deviceContext->OMGetRenderTargets(0, nullptr, dsv.GetAddressOf());
    if (dsv)
    {
        deviceContext->ClearDepthStencilView(dsv.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    }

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
        float clientW = static_cast<float>(clientRect.right - clientRect.left);
        float clientH = static_cast<float>(clientRect.bottom - clientRect.top);
        float mouseX = static_cast<float>(mouseState.x) * (screenW / clientW);
        float mouseY = static_cast<float>(mouseState.y) * (screenH / clientH);

        float itemCenterX =
            mouseX + ((m_draggingItem->GetWidth() / 2.0f) - m_dragOffsetGridX - 0.5f) * (SLOT_SIZE + PADDING);
        float itemCenterY =
            mouseY + ((m_draggingItem->GetHeight() / 2.0f) - m_dragOffsetGridY - 0.5f) * (SLOT_SIZE + PADDING);

        m_draggingItem->DrawIcon(deviceContext, context.commonStates, view, proj,
                                 SimpleMath::Vector3(itemCenterX, itemCenterY, 0.0f));
    }

    // ==========================================
    // 3. 最前面の描画 (ツールチップとメニュー)
    // ==========================================
    deviceContext->OMSetDepthStencilState(context.commonStates.DepthNone(), 0);

    m_spriteBatch->Begin();

    // ホバー時のアイテム名（ツールチップ）描画
    if (m_hoveredItem && !m_draggingItem && !m_showContextMenu)
    {
        float tX = m_hoverPos.x + TOOLTIP_OFFSET_X;
        float tY = m_hoverPos.y + TOOLTIP_OFFSET_Y;

        DrawRect(tX, tY, TOOLTIP_WIDTH, TOOLTIP_HEIGHT, Colors::Black * 0.8f);

        if (m_textRenderer)
        {
            std::string name = m_hoveredItem->GetName();
            std::wstring wname(name.begin(), name.end());

            RECT textRect = {static_cast<LONG>(tX + TEXT_PADDING_X), static_cast<LONG>(tY),
                             static_cast<LONG>(tX + TOOLTIP_WIDTH), static_cast<LONG>(tY + TOOLTIP_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), wname.c_str(), textRect,
                                             Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Left, 0.6f);
        }
    }

    // コンテキストメニューの描画
    if (m_showContextMenu)
    {
        float mX = m_contextMenuPos.x;
        float mY = m_contextMenuPos.y;

        DrawRect(mX, mY, CONTEXT_MENU_WIDTH, CONTEXT_MENU_HEIGHT, Colors::DarkRed * 0.9f);
        DrawRect(mX + MENU_INNER_OFFSET, mY + MENU_INNER_OFFSET, CONTEXT_MENU_WIDTH - (MENU_INNER_OFFSET * 2.0f),
                 CONTEXT_MENU_HEIGHT - (MENU_INNER_OFFSET * 2.0f), Colors::IndianRed * 0.9f);

        if (m_textRenderer)
        {
            RECT textRect = {static_cast<LONG>(mX + TEXT_PADDING_X), static_cast<LONG>(mY),
                             static_cast<LONG>(mX + CONTEXT_MENU_WIDTH), static_cast<LONG>(mY + CONTEXT_MENU_HEIGHT)};
            m_textRenderer->DrawStringInRect(m_spriteBatch.get(), L"Drop Item", textRect, Color(1.0f, 1.0f, 1.0f, 1.0f),
                                             TextAlignment::Left, 0.5f);
        }
    }

    m_spriteBatch->End();
    deviceContext->OMSetDepthStencilState(context.commonStates.DepthDefault(), 0);
}

/**
 * @brief 四角形を描画する関数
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
 * @brief 捨てられたアイテムのリストを取得し、リストをクリアします。
 */
std::vector<std::shared_ptr<Item>> Inventory::GetAndClearDroppedItems()
{
    std::vector<std::shared_ptr<Item>> dropped = m_droppedItems;
    m_droppedItems.clear();
    return dropped;
}

/**
 * @brief インベントリを初期状態に戻す関数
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
 * @brief インベントリ内の全アイテムの合計価値（スコア）を計算する
 * @return スコア
 */
int Inventory::GetTotalValue() const
{
    int total = 0;
    for (const auto& item : m_items)
    {
        total += item->GetValue();
    }
    return total;
}

/**
 * @brief アイテムを指定した位置に配置できるかを判定する関数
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
 * @brief アイテムを指定した位置に配置する関数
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
 * @brief アイテムを自動で配置する関数。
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
 * @brief アイテムをグリッドから取り出す関数。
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
 * @brief 指定したアイテムがグリッド上のどこにあるか（左上の座標）を検索するヘルパー関数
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