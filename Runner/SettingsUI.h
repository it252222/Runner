#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
#include <SpriteBatch.h>
#include <memory>
#include <wrl/client.h>

/**
 * @brief 設定画面のUIを描画・制御する汎用クラス
 */
class SettingsUI
{
public:
    /**
     * @brief 設定画面での操作結果
     */
    enum class Result
    {
        None,         // 操作なし、または継続
        Close,        // 閉じるボタンが押された
        ReturnToTitle // タイトルへ戻るボタンが押された
    };

    /**
     * @brief 設定画面の現在の状態
     */
    enum class State
    {
        Main,        // 通常の設定画面
        ConfirmTitle // タイトルへ戻る確認ダイアログ
    };

    /**
     * @brief コンストラクタ。
     */
    SettingsUI();

    /**
     * @brief UI描画用のテクスチャやリソースを初期化します。
     * @param context ゲームコンテキスト
     */
    void Initialize(GameContext& context);

    /**
     * @brief 設定画面を開いた際に、画面状態やマウスのクリック判定を初期化します。
     */
    void ResetState();

    /**
     * @brief マウス入力を受け取り、スライダーの調整やボタンのクリック判定を行います。
     * @param context ゲームコンテキスト
     * @param inGame ゲーム中かどうかのフラグ（trueならタイトルへ戻るボタンを表示）
     * @return ユーザーの操作結果
     */
    Result Update(GameContext& context, bool inGame);

    /**
     * @brief 設定画面の半透明背景、スライダー、ボタンなどのUIを描画します。
     * @param context ゲームコンテキスト
     * @param textRenderer テキスト描画クラスのポインタ
     * @param inGame ゲーム中かどうかのフラグ
     */
    void Draw(GameContext& context, TextRenderer* textRenderer, bool inGame);

private:
    // --- レイアウト定数 ---
    static constexpr float SLIDER_WIDTH = 400.0f;
    static constexpr float SLIDER_HALF_W = SLIDER_WIDTH / 2.0f;
    static constexpr float SLIDER_HEIGHT = 10.0f;
    static constexpr float KNOB_WIDTH = 10.0f;
    static constexpr float KNOB_HALF_W = KNOB_WIDTH / 2.0f;
    static constexpr float KNOB_HEIGHT = 30.0f;
    static constexpr float SLIDER_HIT_PAD = 20.0f;

    static constexpr float BUTTON_WIDTH = 200.0f;
    static constexpr float BUTTON_HALF_W = BUTTON_WIDTH / 2.0f;
    static constexpr float BUTTON_HEIGHT = 40.0f;

    static constexpr float TITLE_Y = -180.0f;
    static constexpr float SENS_TEXT_Y = -110.0f;
    static constexpr float SENS_SLIDER_Y = -60.0f;
    static constexpr float VOL_TEXT_Y = -20.0f;
    static constexpr float VOL_SLIDER_Y = 30.0f;
    static constexpr float CLOSE_BTN_Y = 100.0f;
    static constexpr float TITLE_BTN_Y = 160.0f;

    static constexpr float SENS_MIN = 0.1f;
    static constexpr float SENS_MAX = 3.0f;
    static constexpr float SENS_RANGE = SENS_MAX - SENS_MIN;

    // --- 確認ダイアログ用のレイアウト定数 ---
    static constexpr float CONFIRM_MSG_Y = -50.0f;
    static constexpr float CONFIRM_BTN_Y = 50.0f;
    static constexpr float CONFIRM_BTN_WIDTH = 100.0f;
    static constexpr float CONFIRM_BTN_HEIGHT = 40.0f;
    static constexpr float CONFIRM_YES_X = -120.0f;
    static constexpr float CONFIRM_NO_X = 20.0f;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;

    State m_state = State::Main;
    bool m_prevLeftButton = false;
    bool m_ignoreNextRelease = false; // ★追加: 開いた直後の誤爆を防止するフラグ

    void DrawRect(float x, float y, float w, float h, DirectX::SimpleMath::Color color);
};