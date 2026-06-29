// Inventory.h
#pragma once
#include "LootObject/Item.h"
#include "GameContext.h"
#include <memory>
#include <vector>
#include <SpriteBatch.h>

// グリッドサイズ
constexpr int INVENTORY_WIDTH = 10;
constexpr int INVENTORY_HEIGHT = 10;

class Inventory
{
public:
    // コンストラクタ
    Inventory();

    // 初期化関数
    void Initialize(GameContext& context);
    // 更新関数
    void Update(GameContext& context);
    // 描画関数
    void Draw(GameContext& context);

    // アイテム管理のロジック関数
    bool CanPlaceItem(const Item* item, int startX, int startY) const;
    // アイテムを配置する関数
    bool PlaceItem(std::shared_ptr<Item> item, int startX, int startY);
    // アイテムを自動で配置する関数
    bool AutoAddItem(std::shared_ptr<Item> item);
    // アイテムをグリッドから取り出す関数
    std::shared_ptr<Item> TakeItem(int gridX, int gridY, int& outStartX, int& outStartY);
    // 指定したグリッド位置にあるアイテムを取得する関数
    std::shared_ptr<Item> GetItemAt(int x, int y) const
    {
        return m_grid[y][x];
    }
    // アイテムを回転させる関数
    void Clear();

private:
    // データ管理
    std::shared_ptr<Item> m_grid[INVENTORY_HEIGHT]
                                [INVENTORY_WIDTH]; // グリッド上のアイテム配置
    std::vector<std::shared_ptr<Item>> m_items; // 配置されているアイテムのリスト

    // UI・描画管理
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture; // 単色テクスチャ（白）
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // アイテムの描画に使用

    // UIの配置設定
    const float m_slotSize = 45.0f; // スロットのサイズ（ピクセル）
    const float m_padding = 2.0f;   // スロット間の余白（ピクセル）
    DirectX::XMFLOAT2 m_uiOrigin = {100.0f, 100.0f}; // UIの左上の位置

    // ドラッグ中の状態
    std::shared_ptr<Item> m_draggingItem = nullptr; // ドラッグ中のアイテム
    int m_dragOffsetGridX = 0;                      // ドラッグ開始時のグリッド内のオフセットX
    int m_dragOffsetGridY = 0;                      // ドラッグ開始時のグリッド内のオフセットY
    int m_originalStartX = 0;                       // ドラッグ開始時のアイテムのグリッド上の開始X位置
    int m_originalStartY = 0;                       // ドラッグ開始時のアイテムのグリッド上の開始Y位置

    bool m_prevLeftButtonState = false; // 前フレームの左クリック状態
    bool m_prevRKeyState = false;       // 前フレームのRキーの状態

    // 四角形を描画する
    void DrawRect(float x, float y, float width, float height, DirectX::FXMVECTOR color);
};