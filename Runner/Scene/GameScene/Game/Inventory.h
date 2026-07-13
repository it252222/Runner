// Inventory.h
#pragma once
#include "LootObject/Item.h"
#include "GameContext.h"
#include <memory>
#include <vector>
#include <SpriteBatch.h>

constexpr int INVENTORY_WIDTH = 10;
constexpr int INVENTORY_HEIGHT = 10;

// インベントリのUI管理とアイテムの配置判定を行うクラス
class Inventory
{
public:
    Inventory();
    void Initialize(GameContext& context);
    void Update(GameContext& context);
    void Draw(GameContext& context); // ここで3Dアイコンも描画します

    bool CanPlaceItem(const Item* item, int startX, int startY) const;
    bool PlaceItem(std::shared_ptr<Item> item, int startX, int startY);
    bool AutoAddItem(std::shared_ptr<Item> item);
    std::shared_ptr<Item> TakeItem(int gridX, int gridY, int& outStartX, int& outStartY);
    std::shared_ptr<Item> GetItemAt(int x, int y) const
    {
        return m_grid[y][x];
    }
    void Clear();

    // リザルト画面計算用
    int GetTotalValue() const;
    const std::vector<std::shared_ptr<Item>>& GetItems() const
    {
        return m_items;
    }

private:
    std::shared_ptr<Item> m_grid[INVENTORY_HEIGHT][INVENTORY_WIDTH];
    std::vector<std::shared_ptr<Item>> m_items;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;

    const float m_slotSize = 45.0f;
    const float m_padding = 2.0f;
    DirectX::XMFLOAT2 m_uiOrigin = {100.0f, 100.0f};

    std::shared_ptr<Item> m_draggingItem = nullptr;
    int m_dragOffsetGridX = 0;
    int m_dragOffsetGridY = 0;
    int m_originalStartX = 0;
    int m_originalStartY = 0;

    bool m_prevLeftButtonState = false;
    bool m_prevRKeyState = false;

    void DrawRect(float x, float y, float width, float height, DirectX::FXMVECTOR color);
    bool FindItemPosition(std::shared_ptr<Item> item, int& outX, int& outY) const; // ★アイテムの座標検索ヘルパー
};