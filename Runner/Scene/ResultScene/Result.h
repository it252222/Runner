#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
#include "../GameScene/Game/LootObject/Item.h"
#include <vector>
#include <string>
#include <wrl/client.h>
#include <SpriteBatch.h>
#include <memory>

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

    // メンバ変数
    bool m_isActive = false;     // リザルト画面がアクティブかどうか
    int m_totalValue = 0;        // 持ち帰ったアイテムの合計金額
    float m_displayValue = 0.0f; // 画面上でカウントアップ表示中のスコア値

    // 売却演出用変数
    float m_startDelayTimer = 0.0f; // 画面表示後に売り始めるまでの待機時間タイマー
    float m_sellTimer = 0.0f;       // 次のアイテムが売却されるまでの経過時間タイマー
    int m_soldCount = 0;            // これまでに売却完了したアイテムの数
    bool m_isAllSold = false;       // すべてのアイテムの売却が完了したかどうか

    // 演出・アニメーション用変数
    float m_blinkTimer = 0.0f;                     // タイトルへ戻る案内メッセージの点滅用タイマー
    float m_modelTimer = 0.0f;                     // 3Dモデルの浮遊・回転アニメーション用タイマー
    std::vector<std::shared_ptr<Item>> m_rawItems; // 3Dモデル描画用に保持するアイテムの実体リスト

    // リザルトの表示用データ構造体
    struct ResultItem
    {
        std::wstring name; // アイテム名
        int value;         // アイテムの売却価値
    };
    std::vector<ResultItem> m_extractedItems; // 売却対象のアイテム一覧

    // DirectX関連リソース
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture; // 背景用の白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // 2Dスプライト描画用バッチ
    std::unique_ptr<DirectX::CommonStates> m_states;                 // スプライト描画のステート管理
    std::unique_ptr<TextRenderer> m_textRenderer;                    // フォント描画用レンダラー

    // 定数パラメータ
    static constexpr float START_DELAY = 2.0f;                  // 全て表示した後に売り始めるまでの待機時間
    static constexpr float SELL_INTERVAL = 0.4f;                // 1つのアイテムが売却される間隔
    static constexpr float BG_ALPHA = 0.85f;                    // 背景の黒の透明度
    static constexpr float TITLE_POS_X = 50.0f;                 // 画面左上のタイトルの基準X座標
    static constexpr float TITLE_POS_Y = 50.0f;                 // 画面左上のタイトルの基準Y座標
    static constexpr float LIST_START_Y = 150.0f;               // レシート表示の開始Y座標
    static constexpr float LIST_ROW_SPACING = 40.0f;            // リストの行ごとの間隔
    static constexpr float ITEM_ROW_HEIGHT = 35.0f;             // アイテム行あたりの高さ
    static constexpr float SCORE_BOTTOM_OFFSET = 100.0f;        // 画面下部からスコア表示までのオフセット
    static constexpr float SCORE_LABEL_OFFSET_Y = 30.0f;        // スコアラベルのY方向オフセット
    static constexpr float RIGHT_MARGIN = 50.0f;                // 画面右端からのマージン
    static constexpr int WHITE_TEXTURE_DIM = 1;                 // 白テクスチャの解像度
    static constexpr uint32_t WHITE_TEXTURE_COLOR = 0xFFFFFFFF; // 白テクスチャの色データ
};