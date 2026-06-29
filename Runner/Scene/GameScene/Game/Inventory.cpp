// Inventory.cpp
#include "pch.h"
#include "Inventory.h"
#include <Mouse.h>

using namespace DirectX;

/* 
* @details インベントリのコンストラクタ。アイテムの配置を初期化する。
* 
* @return なし
 */
Inventory::Inventory()
{
    Clear();
}

/*
* @details インベントリの初期化関数
* 
 * @param context
 * 
* @return なし
*/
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

/*
 * @details インベントリの更新関数
 * 
 * @param context
 * 
 * @return なし
 */
void Inventory::Update(GameContext& context)
{
    context;

    auto mouseState = Mouse::Get().GetState();
    bool isLeftPressed = mouseState.leftButton;

    auto kbState = DirectX::Keyboard::Get().GetState();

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

    // 回転処理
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

    m_prevLeftButtonState = isLeftPressed;
    m_prevRKeyState = kbState.R;
}

/*
 * @details インベントリの描画関数
 * 
 * @param context
 * 
 * @return なし
 */
void Inventory::Draw(GameContext& context)
{
    context;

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

/*
 * @details 四角形を描画する関数
 * 
 * @param x 描画する四角形の左上のX座標
 * @param y 描画する四角形の左上のY座標
 * @param width 描画する四角形の幅
 * @param height 描画する四角形の高さ
 * @param color 描画する四角形の色
 * 
 * @return なし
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

/*
 * @details インベントリを初期状態に戻す関数
 * 
 * @return なし
 */
void Inventory::Clear()
{
    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
            m_grid[y][x] = nullptr;
    m_items.clear();
}

/*
 * @details アイテムを指定した位置に配置できるかを判定する関数
 * 
 * @param item 配置するアイテム
 * @param startX 配置する位置のX座標
 * @param startY 配置する位置のY座標
 * 
 * @return 配置できる場合はtrue、そうでない場合はfalse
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

/*
 * @details アイテムを指定した位置に配置する関数
 * 
 * @param item 配置するアイテム
 * @param startX 配置する位置のX座標
 * @param startY 配置する位置のY座標
 * 
 * @return 配置に成功した場合はtrue、そうでない場合はfalse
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

/*
 * @details アイテムを自動で配置する関数。グリッドを上から順にスキャンして、最初に配置できる場所にアイテムを置く。
 *
 * @param item 配置するアイテム
 *
 * @return 配置に成功した場合はtrue、そうでない場合はfalse
 */
bool Inventory::AutoAddItem(std::shared_ptr<Item> item)
{
    // グリッドを上から順にスキャンして、最初に配置できる場所にアイテムを置く
    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
        {
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
            {
            if (PlaceItem(item, x, y))
                return true;
        }
    }
    return false;
}

/*
 * @details
 * アイテムをグリッドから取り出す関数。指定したグリッド位置にアイテムがあれば、それをグリッドから外して返す。アイテムの開始位置はoutStartX、outStartYに格納される。
 * 
 * @param gridX 取り出すアイテムがあるグリッドのX座標
 * @param gridY 取り出すアイテムがあるグリッドのY座標
 * @param outStartX 取り出すアイテムのグリッド上の開始X座標を格納する参照
 * @param outStartY 取り出すアイテムのグリッド上の開始Y座標を格納する参照
 * 
 * @return 取り出したアイテムの共有ポインタ。指定位置にアイテムがない場合はnullptr
 */
std::shared_ptr<Item> Inventory::TakeItem(int gridX, int gridY, int& outStartX, int& outStartY)
{
    if (gridX < 0 || gridX >= INVENTORY_WIDTH || gridY < 0 || gridY >= INVENTORY_HEIGHT)
        return nullptr;
    std::shared_ptr<Item> targetItem = m_grid[gridY][gridX];
    if (!targetItem)
        return nullptr;

    bool found = false;
    // グリッドをスキャンして、targetItemが配置されている最初の位置を見つける
    for (int y = 0; y < INVENTORY_HEIGHT && !found; ++y)
    {
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
        {
            // 最初に見つかった位置をアイテムの開始位置とする
            if (m_grid[y][x] == targetItem)
            {
                outStartX = x;
                outStartY = y;
                found = true;
                break;
            }
        }
    }

    // アイテムをグリッドから外す
    for (int y = 0; y < INVENTORY_HEIGHT; ++y)
        for (int x = 0; x < INVENTORY_WIDTH; ++x)
            // targetItemと同じアイテムが配置されているマスをすべてnullptrにする
            if (m_grid[y][x] == targetItem)
                m_grid[y][x] = nullptr;

    // m_itemsからtargetItemを削除する
    for (auto it = m_items.begin(); it != m_items.end(); ++it)
    {
        // targetItemと同じアイテムを見つけたら削除してループを抜ける
        if (*it == targetItem)
        {
            m_items.erase(it);
            break;
        }
    }
    return targetItem;
}