#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
#include <SpriteBatch.h>
#include <memory>
#include <wrl/client.h>

// 設定画面のUIを描画・制御するクラス
class SettingsUI
{
public:
    // 設定画面の結果
    enum class Result
    {
        None,
        Close,
        ReturnToTitle
    };

    // 設定画面の状態
    enum class State
    {
        Main,
        ConfirmTitle
    };

    SettingsUI();

    // 初期化処理
    void Initialize(GameContext& context);

    // 状態のリセット
    void ResetState();

    // 更新処理
    Result Update(GameContext& context, bool inGame);

    // 描画処理
    void Draw(GameContext& context, TextRenderer* textRenderer, bool inGame);

private:
    // スケール計算済みの画面レイアウト情報
    struct LayoutMetrics
    {
        float screenW;
        float screenH;
        float cx;
        float cy;
        float uiScale;
        float scaledSliderW;
        float scaledSliderHalfW;
        float scaledSliderH;
        float scaledBtnW;
        float scaledBtnHalfW;
        float scaledBtnH;
    };

    LayoutMetrics CalculateLayout(GameContext& context) const;

    // レイアウト
    static constexpr float SLIDER_WIDTH = 400.0f;               // スライダー幅
    static constexpr float SLIDER_HALF_W = SLIDER_WIDTH / 2.0f; // スライダー半幅
    static constexpr float SLIDER_HEIGHT = 10.0f;               // スライダー高さ
    static constexpr float KNOB_WIDTH = 10.0f;                  // つまみ幅
    static constexpr float KNOB_HALF_W = KNOB_WIDTH / 2.0f;     // つまみ半幅
    static constexpr float KNOB_HEIGHT = 30.0f;                 // つまみ高さ
    static constexpr float SLIDER_HIT_PAD = 20.0f;              // スライダー判定パディング

    static constexpr float BUTTON_WIDTH = 200.0f;               // ボタン幅
    static constexpr float BUTTON_HALF_W = BUTTON_WIDTH / 2.0f; // ボタン半幅
    static constexpr float BUTTON_HEIGHT = 40.0f;               // ボタン高さ

    static constexpr float TITLE_Y = -180.0f;      // タイトルY座標
    static constexpr float SENS_TEXT_Y = -110.0f;  // 感度テキストY座標
    static constexpr float SENS_SLIDER_Y = -60.0f; // 感度スライダーY座標
    static constexpr float VOL_TEXT_Y = -20.0f;    // 音量テキストY座標
    static constexpr float VOL_SLIDER_Y = 30.0f;   // 音量スライダーY座標
    static constexpr float CLOSE_BTN_Y = 100.0f;   // 閉じるボタンY座標
    static constexpr float TITLE_BTN_Y = 160.0f;   // タイトルボタンY座標

    static constexpr float SENS_MIN = 0.1f;                  // 最小感度
    static constexpr float SENS_MAX = 3.0f;                  // 最大感度
    static constexpr float SENS_RANGE = SENS_MAX - SENS_MIN; // 感度範囲

    static constexpr float CONFIRM_MSG_Y = -50.0f;     // 確認メッセージY座標
    static constexpr float CONFIRM_BTN_Y = 50.0f;      // 確認ボタンY座標
    static constexpr float CONFIRM_BTN_WIDTH = 100.0f; // 確認ボタン幅
    static constexpr float CONFIRM_BTN_HEIGHT = 40.0f; // 確認ボタン高さ
    static constexpr float CONFIRM_YES_X = -120.0f;    // はいボタンX座標
    static constexpr float CONFIRM_NO_X = 20.0f;       // いいえボタンX座標

    static constexpr float BACKGROUND_ALPHA = 0.85f; // 背景アルファ値

    static constexpr float TITLE_HEIGHT_OFFSET = 50.0f;     // タイトル高さオフセット
    static constexpr float TITLE_TEXT_SCALE = 2.0f;         // タイトル文字スケール
    static constexpr float LABEL_TEXT_SCALE = 1.1f;         // ラベル文字スケール
    static constexpr float BTN_TEXT_SCALE = 1.1f;           // ボタン文字スケール
    static constexpr float CONFIRM_MSG_BOX_HALF_W = 300.0f; // 確認メッセージボックス半幅
    static constexpr float CONFIRM_BTN_TEXT_SCALE = 1.0f;   // 確認ボタン文字スケール

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture; // 白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // スプライトバッチ

    State m_state = State::Main;      // 現在の状態
    bool m_ignoreNextRelease = false; // 開いた瞬間のリリース無視フラグ

    void DrawRect(float x, float y, float w, float h, DirectX::SimpleMath::Color color);
};