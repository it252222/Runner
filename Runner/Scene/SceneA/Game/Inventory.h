// Inventory.h
#pragma once
#include "Item.h"
#include "GameContext.h"
#include <memory>
#include <vector>
#include <SpriteBatch.h>

// 定数でグリッドサイズを調整可能にする
constexpr int INVENTORY_WIDTH = 10;
constexpr int INVENTORY_HEIGHT = 10;

class Inventory
{
public:
    Inventory();

    // ==========================================
    // メインループから呼ばれる関数群
    // ==========================================
    void Initialize(GameContext& context);
    void Update(GameContext& context);
    void Draw(GameContext& context);

    // ==========================================
    // アイテム管理のロジック関数
    // ==========================================
    bool CanPlaceItem(const Item* item, int startX, int startY) const;
    bool PlaceItem(std::shared_ptr<Item> item, int startX, int startY);
    bool AutoAddItem(std::shared_ptr<Item> item);
    std::shared_ptr<Item> TakeItem(int gridX, int gridY, int& outStartX, int& outStartY);
    std::shared_ptr<Item> GetItemAt(int x, int y) const
    {
        return m_grid[y][x];
    }
    void Clear();

private:
    // --- データ管理 ---
    std::shared_ptr<Item> m_grid[INVENTORY_HEIGHT][INVENTORY_WIDTH];
    std::vector<std::shared_ptr<Item>> m_items;

    // --- UI・描画管理 ---
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;

    // UIの配置設定
    const float m_slotSize = 45.0f;
    const float m_padding = 2.0f;
    DirectX::XMFLOAT2 m_uiOrigin = {100.0f, 100.0f};

    // ドラッグ（操作）中の状態
    std::shared_ptr<Item> m_draggingItem = nullptr;
    int m_dragOffsetGridX = 0;
    int m_dragOffsetGridY = 0;
    int m_originalStartX = 0;
    int m_originalStartY = 0;

    bool m_prevLeftButtonState = false;
    bool m_prevRKeyState = false;

    // 便利関数：単色の四角形を描画する
    void DrawRect(float x, float y, float width, float height, DirectX::FXMVECTOR color);
};