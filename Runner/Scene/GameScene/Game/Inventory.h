#pragma once
#include "LootObject/Item.h"
#include "GameContext.h"
#include "TextRenderer.h"
#include <memory>
#include <vector>
#include <SpriteBatch.h>

constexpr int INVENTORY_WIDTH = 10;
constexpr int INVENTORY_HEIGHT = 10;

/**
 * @brief インベントリのUI管理、アイテムの配置判定、ドラッグ操作などを制御するクラス。
 */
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
    bool RemoveItemByName(const std::string& name);
    std::shared_ptr<Item> TakeItem(int gridX, int gridY, int& outStartX, int& outStartY);
    std::shared_ptr<Item> GetItemAt(int x, int y) const
    {
        return m_grid[y][x];
    }
    void Clear();

    int GetTotalValue() const;
    const std::vector<std::shared_ptr<Item>>& GetItems() const
    {
        return m_items;
    }

    /**
     * @brief 捨てられたアイテムのリストを取得し、リストをクリアします。
     * @return 捨てられたアイテムの配列
     */
    std::vector<std::shared_ptr<Item>> GetAndClearDroppedItems();

private:
    std::shared_ptr<Item> m_grid[INVENTORY_HEIGHT][INVENTORY_WIDTH];
    std::vector<std::shared_ptr<Item>> m_items;
    std::vector<std::shared_ptr<Item>> m_droppedItems;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<TextRenderer> m_textRenderer;

    // --- UI Layout Constants ---
    static constexpr float SLOT_SIZE = 45.0f; // 1マスのサイズ
    static constexpr float PADDING = 2.0f; // マスとマスの間の隙間

    static constexpr float TOOLTIP_OFFSET_X = 15.0f; // マウスカーソルからツールチップまでのXオフセット
    static constexpr float TOOLTIP_OFFSET_Y = 15.0f; // マウスカーソルからツールチップまでのYオフセット
    static constexpr float TOOLTIP_WIDTH = 150.0f;   // ツールチップの幅
    static constexpr float TOOLTIP_HEIGHT = 30.0f;   // ツールチップの高さ

    static constexpr float CONTEXT_MENU_WIDTH = 110.0f; // コンテキストメニューの幅
    static constexpr float MENU_ITEM_HEIGHT = 30.0f;    // コンテキストメニューの1項目あたりの高さ
    static constexpr float CONTEXT_MENU_HEIGHT = MENU_ITEM_HEIGHT * 2.0f; // コンテキストメニューの全体の高さ
    static constexpr float MENU_INNER_OFFSET = 2.0f; // メニューボタン内側の枠線の太さ
    static constexpr float TEXT_PADDING_X = 10.0f;   // メニューやツールチップ内のテキストの左側余白

    // --- 詳細画面のレイアウト・アニメーション定数 ---
    static constexpr float INSPECT_VIEW_X_RATIO = 0.55f; // 詳細パネルのX座標,割合
    static constexpr float INSPECT_VIEW_Y_RATIO = 0.15f; // 詳細パネルのY座標,割合
    static constexpr float INSPECT_VIEW_W_RATIO = 0.40f; // 詳細パネルの幅
    static constexpr float INSPECT_VIEW_H_RATIO = 0.70f; // 詳細パネルの高さ

    static constexpr float INSPECT_PANEL_MARGIN = 4.0f;   // 詳細パネルの外枠と内側の黒背景との余白
    static constexpr float INSPECT_TEXT_MARGIN_X = 20.0f; // 詳細パネル内のテキスト全体の左側余白

    static constexpr float INSPECT_NAME_OFFSET_Y = 20.0f; // アイテム名テキストのY座標オフセット,上側から
    static constexpr float INSPECT_NAME_HEIGHT = 50.0f;   // アイテム名テキストを描画する矩形の高さ

    static constexpr float INSPECT_PRICE_OFFSET_BOTTOM = 80.0f; // 価格テキストのY座標オフセット
    static constexpr float INSPECT_PRICE_HEIGHT = 40.0f; // 価格テキストを描画する矩形の高さ

    static constexpr float INSPECT_DESC_Y_RATIO = 0.6f; // 説明文テキストのY座標
    static constexpr float INSPECT_HINT_OFFSET_BOTTOM = 30.0f; // 閉じる操作のヒントテキストのY座標オフセット

    static constexpr float INSPECT_MODEL_X_RATIO = 0.5f; // 詳細用3DモデルのX座標　パネル幅に対する割合
    static constexpr float INSPECT_MODEL_Y_RATIO = 0.45f; // 詳細用3DモデルのY座標　パネル高さに対する割合

    static constexpr float ROTATION_SPEED = 1.0f; // 詳細画面の3Dモデルの回転速度
    static constexpr float BG_DARKEN_ALPHA = 0.7f; // インベントリを開いているときの背景のアルファ値

    DirectX::XMFLOAT2 m_uiOrigin = {100.0f, 100.0f};

    std::shared_ptr<Item> m_draggingItem = nullptr;
    int m_dragOffsetGridX = 0;
    int m_dragOffsetGridY = 0;
    int m_originalStartX = 0;
    int m_originalStartY = 0;

    bool m_prevLeftButtonState = false;
    bool m_prevRightButtonState = false;
    bool m_prevRKeyState = false;

    std::shared_ptr<Item> m_hoveredItem = nullptr;
    DirectX::XMFLOAT2 m_hoverPos = {0.0f, 0.0f};
    bool m_showContextMenu = false;
    DirectX::XMFLOAT2 m_contextMenuPos = {0.0f, 0.0f};
    std::shared_ptr<Item> m_contextMenuItem = nullptr;

    bool m_showInspectView = false;
    std::shared_ptr<Item> m_inspectItem = nullptr;
    float m_inspectRotationY = 0.0f;

    void DrawRect(float x, float y, float width, float height, DirectX::FXMVECTOR color);
    bool FindItemPosition(std::shared_ptr<Item> item, int& outX, int& outY) const;
};