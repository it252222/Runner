#pragma once
#include "LootObject/Item.h"
#include "GameContext.h"
#include "TextRenderer.h"
#include <memory>
#include <vector>
#include <SpriteBatch.h>

// インベントリ寸法定数
constexpr int INVENTORY_WIDTH = 10;  // インベントリの横幅（マス数）
constexpr int INVENTORY_HEIGHT = 10; // インベントリの縦幅（マス数）

class Inventory
{
private:
    // レイアウト定数
    static constexpr float SLOT_SIZE = 45.0f; // 1マスのサイズ（ピクセル）
    static constexpr float PADDING = 2.0f;    // マス間の隙間（ピクセル）

    static constexpr float TOOLTIP_OFFSET_X = 15.0f; // マウスからのツールチップXオフセット
    static constexpr float TOOLTIP_OFFSET_Y = 15.0f; // マウスからのツールチップYオフセット
    static constexpr float TOOLTIP_WIDTH = 150.0f;   // ツールチップの幅
    static constexpr float TOOLTIP_HEIGHT = 30.0f;   // ツールチップの高さ

    static constexpr float CONTEXT_MENU_WIDTH = 110.0f;                   // コンテキストメニューの幅
    static constexpr float MENU_ITEM_HEIGHT = 30.0f;                      // メニュー1項目の高さ
    static constexpr float CONTEXT_MENU_HEIGHT = MENU_ITEM_HEIGHT * 2.0f; // コンテキストメニューの全体高さ
    static constexpr float MENU_INNER_OFFSET = 2.0f;                      // メニュー内側枠線オフセット
    static constexpr float TEXT_PADDING_X = 10.0f;                        // テキストの左右パディング

    // 詳細画面定数
    static constexpr float INSPECT_VIEW_X_RATIO = 0.55f; // 詳細パネルX座標比率
    static constexpr float INSPECT_VIEW_Y_RATIO = 0.15f; // 詳細パネルY座標比率
    static constexpr float INSPECT_VIEW_W_RATIO = 0.40f; // 詳細パネル幅比率
    static constexpr float INSPECT_VIEW_H_RATIO = 0.70f; // 詳細パネル高さ比率

    static constexpr float INSPECT_PANEL_MARGIN = 4.0f;   // パネル内側マージン
    static constexpr float INSPECT_TEXT_MARGIN_X = 20.0f; // 詳細テキスト左側マージン

    static constexpr float INSPECT_NAME_OFFSET_Y = 20.0f; // アイテム名Yオフセット
    static constexpr float INSPECT_NAME_HEIGHT = 50.0f;   // アイテム名描画高さ

    static constexpr float INSPECT_PRICE_OFFSET_BOTTOM = 80.0f; // 価格下部オフセット
    static constexpr float INSPECT_PRICE_HEIGHT = 40.0f;        // 価格描画高さ

    static constexpr float INSPECT_DESC_Y_RATIO = 0.6f;        // 説明文Y座標比率
    static constexpr float INSPECT_HINT_OFFSET_BOTTOM = 30.0f; // ヒント下部オフセット

    static constexpr float INSPECT_MODEL_X_RATIO = 0.5f;  // 3Dモデル表示X座標比率
    static constexpr float INSPECT_MODEL_Y_RATIO = 0.45f; // 3Dモデル表示Y座標比率

    static constexpr float ROTATION_SPEED = 1.0f;  // 3Dモデル回転速度
    static constexpr float BG_DARKEN_ALPHA = 0.7f; // 背景暗転アルファ値

    // 描画色のアルファ値
    static constexpr float GRID_BG_ALPHA = 0.8f;       // マス目全体の背景アルファ
    static constexpr float SLOT_FILLED_ALPHA = 0.3f;   // アイテムがあるマスのアルファ
    static constexpr float SLOT_EMPTY_ALPHA = 0.3f;    // 空きマスのアルファ
    static constexpr float DRAG_PREVIEW_ALPHA = 0.4f;  // ドラッグ中アイテムのプレビューアルファ
    static constexpr float INSPECT_FRAME_ALPHA = 0.9f; // 詳細パネル外枠のアルファ
    static constexpr float INSPECT_BG_ALPHA = 0.8f;    // 詳細パネル内側のアルファ
    static constexpr float TOOLTIP_BG_ALPHA = 0.8f;    // ツールチップ背景のアルファ
    static constexpr float CONTEXT_MENU_ALPHA = 0.9f;  // コンテキストメニューのアルファ

    // テキストのスケール
    static constexpr float TEXT_SCALE_INSPECT_NAME = 1.2f;  // 詳細画面：アイテム名
    static constexpr float TEXT_SCALE_INSPECT_PRICE = 0.8f; // 詳細画面：価格
    static constexpr float TEXT_SCALE_INSPECT_DESC = 0.6f;  // 詳細画面：説明文
    static constexpr float TEXT_SCALE_INSPECT_HINT = 0.5f;  // 詳細画面：操作ヒント
    static constexpr float TEXT_SCALE_TOOLTIP = 0.6f;       // ツールチップ
    static constexpr float TEXT_SCALE_MENU = 0.5f;          // コンテキストメニュー

    // 3Dアイコン描画
    static constexpr float ICON_Y_ANCHOR_DIVISOR = 1.5f; // アイコンのY位置
    static constexpr float ORTHO_NEAR_Z = -1000.0f;      // 正射影のニアクリップ
    static constexpr float ORTHO_FAR_Z = 1000.0f;        // 正射影のファークリップ
    static constexpr float DEPTH_CLEAR_VALUE = 1.0f;     // 深度バッファのクリア値

    static constexpr int INVALID_GRID_POS = -1; // グリッド座標の未設定値

public:
    Inventory();

    void Initialize(GameContext& context); // UI用リソースの初期化
    void Update(GameContext& context);     // マウス・キー入力に応じた更新
    void Draw(GameContext& context);       // インベントリUIの描画

    bool CanPlaceItem(const Item* item, int startX, int startY) const;  // 指定位置に配置可能か判定
    bool PlaceItem(std::shared_ptr<Item> item, int startX, int startY); // 指定位置にアイテムを配置
    bool AutoAddItem(std::shared_ptr<Item> item);                       // 空きマスに自動配置
    bool RemoveItemByName(const std::string& name);                     // 名前で検索して1つ消費
    std::shared_ptr<Item> TakeItem(int gridX, int gridY, int& outStartX,
                                   int& outStartY); // 指定マスのアイテムを取り出す

    // 指定座標のアイテム取得
    inline std::shared_ptr<Item> GetItemAt(int x, int y) const
    {
        return m_grid[y][x];
    }
    void Clear(); // 中身を全て空にする

    int GetTotalValue() const; // 所持アイテムの合計価値

    // アイテムリスト取得
    inline const std::vector<std::shared_ptr<Item>>& GetItems() const
    {
        return m_items;
    }

    std::vector<std::shared_ptr<Item>> GetAndClearDroppedItems(); // 捨てられたアイテムを取得してリストを空にする

private:
    // 画面上の矩形
    struct UiRect
    {
        float x; // 左上X
        float y; // 左上Y
        float w; // 幅
        float h; // 高さ
    };

    std::shared_ptr<Item> m_grid[INVENTORY_HEIGHT][INVENTORY_WIDTH]; // グリッド配置配列
    std::vector<std::shared_ptr<Item>> m_items;                      // 所持アイテムリスト
    std::vector<std::shared_ptr<Item>> m_droppedItems;               // 捨てられたアイテムリスト

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture; // 白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // スプライトバッチ
    std::unique_ptr<TextRenderer> m_textRenderer;                    // テキストレンダラー

    DirectX::XMFLOAT2 m_uiOrigin = {100.0f, 100.0f}; // UI描画原点座標

    std::shared_ptr<Item> m_draggingItem = nullptr; // ドラッグ中アイテム
    int m_dragOffsetGridX = 0;                      // ドラッグオフセットX
    int m_dragOffsetGridY = 0;                      // ドラッグオフセットY
    int m_originalStartX = 0;                       // ドラッグ元開始X
    int m_originalStartY = 0;                       // ドラッグ元開始Y

    bool m_prevLeftButtonState = false;  // 前フレーム左ボタン状態
    bool m_prevRightButtonState = false; // 前フレーム右ボタン状態
    bool m_prevRKeyState = false;        // 前フレームRキー状態

    std::shared_ptr<Item> m_hoveredItem = nullptr;     // ホバー中アイテム
    DirectX::XMFLOAT2 m_hoverPos = {0.0f, 0.0f};       // ホバー座標
    bool m_showContextMenu = false;                    // コンテキストメニュー表示フラグ
    DirectX::XMFLOAT2 m_contextMenuPos = {0.0f, 0.0f}; // コンテキストメニュー座標
    std::shared_ptr<Item> m_contextMenuItem = nullptr; // コンテキストメニュー対象アイテム

    bool m_showInspectView = false;                // 詳細画面表示フラグ
    std::shared_ptr<Item> m_inspectItem = nullptr; // 詳細表示対象アイテム
    float m_inspectRotationY = 0.0f;               // 詳細画面モデル回転角度

    void DrawRect(float x, float y, float width, float height, DirectX::FXMVECTOR color); // 白テクスチャで矩形を描画
    bool FindItemPosition(std::shared_ptr<Item> item, int& outX, int& outY) const;        // アイテムの左上マスを検索

    // ウィンドウ座標のマウス位置を、描画解像度の座標へ変換する
    void ConvertToScreenSpace(GameContext& context, int rawX, int rawY, float& outX, float& outY) const;
    // 詳細パネルの矩形を画面サイズから算出する
    UiRect GetInspectRect(float screenW, float screenH) const;
};