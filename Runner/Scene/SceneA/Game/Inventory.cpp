// Inventory.cpp
#include "pch.h"
#include "Inventory.h"
#include <Mouse.h>

using namespace DirectX;

Inventory::Inventory()
{
    Clear();
}

// ==========================================
// メインループ関数
// ==========================================

void Inventory::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<SpriteBatch>(deviceContext);

    // 1x1ピクセルの純白テクスチャを生成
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
}

void Inventory::Update(GameContext& context)
{
    auto mouseState = Mouse::Get().GetState();
    bool isLeftPressed = mouseState.leftButton;

    auto kbState = DirectX::Keyboard::Get().GetState(); // ← 【追加】キーボードの状態を取得

    float mouseX = float(mouseState.x);
    float mouseY = float(mouseState.y);

    int hoverGridX = static_cast<int>((mouseX - m_uiOrigin.x) / (m_slotSize + m_padding));
    int hoverGridY = static_cast<int>((mouseY - m_uiOrigin.y) / (m_slotSize + m_padding));

    // クリックされた瞬間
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
    // クリックが離された瞬間
    else if (!isLeftPressed && m_prevLeftButtonState)
    {
        if (m_draggingItem)
        {
            int targetStartX = hoverGridX - m_dragOffsetGridX;
            int targetStartY = hoverGridY - m_dragOffsetGridY;

            if (PlaceItem(m_draggingItem, targetStartX, targetStartY))
            {
                m_draggingItem = nullptr;
            }
            else
            {
                PlaceItem(m_draggingItem, m_originalStartX, m_originalStartY);
                m_draggingItem = nullptr;
            }
        }
    }

    // --- 【追加】回転処理 (Rキー) ---
    if (m_draggingItem)
    {
        // Rキーが押された瞬間だけ反応する
        if (kbState.R && !m_prevRKeyState)
        {
            int oldHeight = m_draggingItem->GetHeight();

            // アイテムの形を90度回転
            m_draggingItem->Rotate();

            // 新しい形に合わせてマウスのオフセット座標も回転させて補正
            int newOffsetX = oldHeight - 1 - m_dragOffsetGridY;
            int newOffsetY = m_dragOffsetGridX;
            m_dragOffsetGridX = newOffsetX;
            m_dragOffsetGridY = newOffsetY;
        }
    }
    // --------------------------------

    m_prevLeftButtonState = isLeftPressed;
    m_prevRKeyState = kbState.R; // ← 【追加】Rキーの状態を更新
}

void Inventory::Draw(GameContext& context)
{
    m_spriteBatch->Begin();

    // 1. バックグラウンド（半透明の黒）
    float bgWidth = INVENTORY_WIDTH * (m_slotSize + m_padding) + m_padding;
    float bgHeight = INVENTORY_HEIGHT * (m_slotSize + m_padding) + m_padding;
    DrawRect(m_uiOrigin.x - m_padding, m_uiOrigin.y - m_padding, bgWidth, bgHeight, Colors::DarkSlateGray * 0.8f);

    // 2. グリッドの枠と配置済みアイテムを描画
    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
    {
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
        {
            float posX = m_uiOrigin.x + x * (m_slotSize + m_padding);
            float posY = m_uiOrigin.y + y * (m_slotSize + m_padding);

            auto item = GetItemAt(x, y);
            if (item)
            {
                // アイテムがあるマスは青緑色
                DrawRect(posX, posY, m_slotSize, m_slotSize, Colors::Teal * 0.6f);
            }
            else
            {
                // 空のマスはグレー
                DrawRect(posX, posY, m_slotSize, m_slotSize, Colors::Gray * 0.3f);
            }
        }
    }

    // 3. ドラッグ中のアイテムを描画
    if (m_draggingItem)
    {
        auto mouseState = Mouse::Get().GetState();
        const auto& shape = m_draggingItem->GetShape();

        float mouseX = float(mouseState.x);
        float mouseY = float(mouseState.y);
        float itemTopLeftX = mouseX - (m_dragOffsetGridX * (m_slotSize + m_padding)) - (m_slotSize / 2.0f);
        float itemTopLeftY = mouseY - (m_dragOffsetGridY * (m_slotSize + m_padding)) - (m_slotSize / 2.0f);

        for (int y = 0; y < m_draggingItem->GetHeight(); ++y)
        {
            for (int x = 0; x < m_draggingItem->GetWidth(); ++x)
            {
                if (shape[y][x])
                {
                    float pX = itemTopLeftX + x * (m_slotSize + m_padding);
                    float pY = itemTopLeftY + y * (m_slotSize + m_padding);
                    DrawRect(pX, pY, m_slotSize, m_slotSize, Colors::Orange * 0.7f);
                }
            }
        }
    }

    m_spriteBatch->End();
}

void Inventory::DrawRect(float x, float y, float width, float height, FXMVECTOR color)
{
    RECT rect;
    rect.left = static_cast<LONG>(x);
    rect.top = static_cast<LONG>(y);
    rect.right = static_cast<LONG>(x + width);
    rect.bottom = static_cast<LONG>(y + height);
    m_spriteBatch->Draw(m_whiteTexture.Get(), rect, color);
}

// ==========================================
// アイテム管理のロジック関数 (変更なし)
// ==========================================

void Inventory::Clear()
{
    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
            m_grid[y][x] = nullptr;
    m_items.clear();
}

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

bool Inventory::AutoAddItem(std::shared_ptr<Item> item)
{
    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
            if (PlaceItem(item, x, y))
                return true;
    return false;
}

std::shared_ptr<Item> Inventory::TakeItem(int gridX, int gridY, int& outStartX, int& outStartY)
{
    if (gridX < 0 || gridX >= INVENTORY_WIDTH || gridY < 0 || gridY >= INVENTORY_HEIGHT)
        return nullptr;
    std::shared_ptr<Item> targetItem = m_grid[gridY][gridX];
    if (!targetItem)
        return nullptr;

    bool found = false;
    for (int y = 0; y < INVENTORY_HEIGHT && !found; ++y)
    {
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
        {
            if (m_grid[y][x] == targetItem)
            {
                outStartX = x;
                outStartY = y;
                found = true;
                break;
            }
        }
    }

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
    return targetItem;
}