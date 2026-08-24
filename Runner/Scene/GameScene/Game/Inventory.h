#pragma once
#include "LootObject/Item.h"
#include "GameContext.h"
#include "TextRenderer.h"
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
    void Draw(GameContext& context);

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

    // ★追加: 捨てられたアイテムのリストを取得し、リストを空にする関数
    std::vector<std::shared_ptr<Item>> GetAndClearDroppedItems();

private:
    std::shared_ptr<Item> m_grid[INVENTORY_HEIGHT][INVENTORY_WIDTH];
    std::vector<std::shared_ptr<Item>> m_items;
    std::vector<std::shared_ptr<Item>> m_droppedItems; // ★追加: 捨てられたアイテムの一時保存リスト

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<TextRenderer> m_textRenderer;

    // --- UI Layout Constants (マジックナンバーの排除) ---
    static constexpr float SLOT_SIZE = 45.0f;
    static constexpr float PADDING = 2.0f;

    static constexpr float TOOLTIP_OFFSET_X = 15.0f;
    static constexpr float TOOLTIP_OFFSET_Y = 15.0f;
    static constexpr float TOOLTIP_WIDTH = 150.0f;
    static constexpr float TOOLTIP_HEIGHT = 30.0f;

    static constexpr float CONTEXT_MENU_WIDTH = 110.0f;
    static constexpr float CONTEXT_MENU_HEIGHT = 30.0f;
    static constexpr float MENU_INNER_OFFSET = 2.0f;
    static constexpr float TEXT_PADDING_X = 10.0f;

    DirectX::XMFLOAT2 m_uiOrigin = {100.0f, 100.0f};

    std::shared_ptr<Item> m_draggingItem = nullptr;
    int m_dragOffsetGridX = 0;
    int m_dragOffsetGridY = 0;
    int m_originalStartX = 0;
    int m_originalStartY = 0;

    bool m_prevLeftButtonState = false;
    bool m_prevRightButtonState = false;
    bool m_prevRKeyState = false;

    // ツールチップとコンテキストメニュー用
    std::shared_ptr<Item> m_hoveredItem = nullptr;
    DirectX::XMFLOAT2 m_hoverPos = {0.0f, 0.0f};
    bool m_showContextMenu = false;
    DirectX::XMFLOAT2 m_contextMenuPos = {0.0f, 0.0f};
    std::shared_ptr<Item> m_contextMenuItem = nullptr;

    void DrawRect(float x, float y, float width, float height, DirectX::FXMVECTOR color);
    bool FindItemPosition(std::shared_ptr<Item> item, int& outX, int& outY) const;
};