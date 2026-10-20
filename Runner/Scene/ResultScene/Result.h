#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
#include "../GameScene/Game/LootObject/Item.h"
#include <vector>
#include <string>
#include <wrl/client.h>
#include <SpriteBatch.h>
#include <memory>

// リザルト画面を管理するクラス
class Result
{
public:
    void Initialize(GameContext& context);
    void Update(GameContext& context);
    void Render(GameContext& context);

    void Show(const std::vector<std::shared_ptr<Item>>& items);

    bool IsActive() const
    {
        return m_isActive;
    }

private:
    void CreateBlankTexture(ID3D11Device* device);
    std::wstring ToWString(const std::string& str);

    bool m_isActive = false;     // アクティブ状態フラグ
    int m_totalValue = 0;        // 合計金額
    float m_displayValue = 0.0f; // 表示用カウントアップ値

    struct ResultItem
    {
        std::wstring name; // アイテム名
        int value;         // アイテム価値
    };
    std::vector<ResultItem> m_extractedItems; // 抽出アイテムリスト

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture; // 白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // スプライトバッチ
    std::unique_ptr<DirectX::CommonStates> m_states;                 // コモンステート
    std::unique_ptr<TextRenderer> m_textRenderer;                    // 通常テキストレンダラー
    std::unique_ptr<TextRenderer> m_largeTextRenderer;               // 大型テキストレンダラー

    static constexpr float COUNTUP_THRESHOLD = 0.5f;            // カウントアップ終了判定の閾値
    static constexpr float COUNTUP_SPEED_FACTOR = 5.0f;         // カウントアップ速度係数
    static constexpr float BG_ALPHA = 0.85f;                    // 背景のアルファ値
    static constexpr float TITLE_POS_X = 50.0f;                 // タイトルX座標
    static constexpr float TITLE_POS_Y = 50.0f;                 // タイトルY座標
    static constexpr float LIST_START_Y = 150.0f;               // リスト開始Y座標
    static constexpr float LIST_ROW_SPACING = 40.0f;            // リスト行間隔
    static constexpr float ITEM_ROW_HEIGHT = 35.0f;             // アイテム行の高さ
    static constexpr float SCORE_BOTTOM_OFFSET = 100.0f;        // スコア下部オフセット
    static constexpr float SCORE_LABEL_OFFSET_Y = 30.0f;        // スコアラベルYオフセット
    static constexpr float RIGHT_MARGIN = 50.0f;                // 右側マージン
    static constexpr int WHITE_TEXTURE_DIM = 1;                 // 白テクスチャ寸法
    static constexpr uint32_t WHITE_TEXTURE_COLOR = 0xFFFFFFFF; // 白テクスチャ色値
};