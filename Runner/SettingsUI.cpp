#include "pch.h"
#include "SettingsUI.h"
#include "GameSettings.h"
#include "AudioManager.h"
#include "InputManager.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <algorithm>

/**
 * @brief コンストラクタ
 */
SettingsUI::SettingsUI()
{
}

/**
 * @brief UI描画用のテクスチャやリソースを初期化する
 * @param context ゲームコンテキスト
 */
void SettingsUI::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // UI描画用のSpriteBatchを初期化
    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(deviceContext);

    // 共有の単色白テクスチャを取得
    m_whiteTexture = ResourceManager::GetInstance().GetWhiteTexture(device);

    // 初期状態をリセット
    ResetState();
}

/**
 * @brief 設定画面を開いた際に、画面状態やマウスのクリック判定を初期化する
 */
void SettingsUI::ResetState()
{
    m_state = State::Main;

    // 画面を開いた瞬間にすでに左ボタンが押されていた場合離す操作による誤クリックを防ぐ
    m_ignoreNextRelease = InputManager::GetInstance().IsMouseButtonHeld(InputManager::MouseButton::Left);
}

/**
 * @brief 画面解像度に応じたレイアウト数値を計算する
 */
SettingsUI::LayoutMetrics SettingsUI::CalculateLayout(GameContext& context) const
{
    // 画面サイズと中心座標の取得
    auto size = context.deviceResources.GetOutputSize();
    float sw = static_cast<float>(size.right - size.left);
    float sh = static_cast<float>(size.bottom - size.top);

    // 解像度に応じた動的スケールの計算
    float uiScale = std::max(0.1f, std::min(sw / 1280.0f, sh / 720.0f));

    return LayoutMetrics{
        sw,
        sh,
        sw / 2.0f,
        sh / 2.0f,
        uiScale,
        SLIDER_WIDTH * uiScale,
        SLIDER_HALF_W * uiScale,
        SLIDER_HEIGHT * uiScale,
        BUTTON_WIDTH * uiScale,
        BUTTON_HALF_W * uiScale,
        BUTTON_HEIGHT * uiScale,
    };
}

/**
 * @brief マウス入力を受け取り、スライダーの調整やボタンのクリック判定を行う
 *
 * @param context ゲームコンテキスト
 * @param inGame ゲーム中かどうかのフラグ
 * @return ユーザーの操作結果
 */
SettingsUI::Result SettingsUI::Update(GameContext& context, bool inGame)
{
    auto& inputManager = InputManager::GetInstance();

    bool isLeftPressed = inputManager.IsMouseButtonHeld(InputManager::MouseButton::Left);
    bool isLeftReleased = inputManager.IsMouseButtonUp(InputManager::MouseButton::Left);

    // 開いた直後の誤クリックを無視する処理
    if (isLeftReleased && m_ignoreNextRelease)
    {
        m_ignoreNextRelease = false;
        isLeftReleased = false; // 今回のリリース判定は無効化する
    }

    if (!isLeftPressed && !isLeftReleased)
    {
        return Result::None;
    }

    // 画面座標系とウィンドウのサイズを取得して、マウス座標を正規化する
    HWND hwnd = context.deviceResources.GetWindow();
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);
    float clientW = static_cast<float>(clientRect.right - clientRect.left);
    float clientH = static_cast<float>(clientRect.bottom - clientRect.top);
    if (clientW <= 0.0f || clientH <= 0.0f)
    {
        return Result::None;
    }

    // スケール済みのレイアウト用数値を計算
    LayoutMetrics layout = CalculateLayout(context);

    // X,Y座標を判定に使うため生のマウス状態から取得
    auto mouseState = inputManager.GetMouseState();
    float mouseX = static_cast<float>(mouseState.x) * (layout.screenW / clientW);
    float mouseY = static_cast<float>(mouseState.y) * (layout.screenH / clientH);

    float scaledHitPad = SLIDER_HIT_PAD * layout.uiScale;
    Result res = Result::None;

    // 画面中央を基準として判定を行う
    float cx = layout.cx;
    float cy = layout.cy;
    float uiScale = layout.uiScale;

    // メイン画面の判定
    if (m_state == State::Main)
    {
        // スライダーのドラッグ操作判定
        if (isLeftPressed && mouseX >= cx - layout.scaledSliderHalfW && mouseX <= cx + layout.scaledSliderHalfW)
        {
            // カメラ感度スライダー
            if (mouseY >= cy + (SENS_SLIDER_Y * uiScale) - scaledHitPad &&
                mouseY <= cy + (SENS_SLIDER_Y * uiScale) + layout.scaledSliderH + scaledHitPad)
            {
                float val = std::clamp((mouseX - (cx - layout.scaledSliderHalfW)) / layout.scaledSliderW, 0.0f, 1.0f);
                GameSettings::GetInstance().cameraSensitivity = SENS_MIN + val * SENS_RANGE;
            }

            // マスター音量スライダー
            if (mouseY >= cy + (VOL_SLIDER_Y * uiScale) - scaledHitPad &&
                mouseY <= cy + (VOL_SLIDER_Y * uiScale) + layout.scaledSliderH + scaledHitPad)
            {
                float val = std::clamp((mouseX - (cx - layout.scaledSliderHalfW)) / layout.scaledSliderW, 0.0f, 1.0f);
                GameSettings::GetInstance().masterVolume = val;
                AudioManager::GetInstance().ApplyMasterVolume();
            }
        }

        // ボタンのクリック操作判定
        if (isLeftReleased && mouseX >= cx - layout.scaledBtnHalfW && mouseX <= cx + layout.scaledBtnHalfW)
        {
            // 閉じるボタン
            if (mouseY >= cy + (CLOSE_BTN_Y * uiScale) && mouseY <= cy + (CLOSE_BTN_Y * uiScale) + layout.scaledBtnH)
            {
                res = Result::Close;
            }

            // タイトルへ戻るボタン
            if (inGame && mouseY >= cy + (TITLE_BTN_Y * uiScale) &&
                mouseY <= cy + (TITLE_BTN_Y * uiScale) + layout.scaledBtnH)
            {
                m_state = State::ConfirmTitle;
            }
        }
    }
    // タイトルへ戻る確認画面の判定
    else if (m_state == State::ConfirmTitle)
    {
        // タイトルへ戻る確認画面の判定
        if (isLeftReleased)
        {
            float confirmBtnW = CONFIRM_BTN_WIDTH * uiScale;
            float confirmBtnH = CONFIRM_BTN_HEIGHT * uiScale;

            // Yesボタン
            if (mouseX >= cx + (CONFIRM_YES_X * uiScale) && mouseX <= cx + (CONFIRM_YES_X * uiScale) + confirmBtnW &&
                mouseY >= cy + (CONFIRM_BTN_Y * uiScale) && mouseY <= cy + (CONFIRM_BTN_Y * uiScale) + confirmBtnH)
            {
                res = Result::ReturnToTitle;
            }
            // Noボタン
            else if (mouseX >= cx + (CONFIRM_NO_X * uiScale) && mouseX <= cx + (CONFIRM_NO_X * uiScale) + confirmBtnW &&
                     mouseY >= cy + (CONFIRM_BTN_Y * uiScale) && mouseY <= cy + (CONFIRM_BTN_Y * uiScale) + confirmBtnH)
            {
                m_state = State::Main;
            }
        }
    }

    return res;
}

/**
 * @brief 設定画面の半透明背景、スライダー、ボタンなどのUIを描画する
 *
 * @param context ゲームコンテキスト
 * @param textRenderer テキスト描画クラスのポインタ
 * @param inGame ゲーム中かどうかのフラグ
 */
void SettingsUI::Draw(GameContext& context, TextRenderer* textRenderer, bool inGame)
{
    // 非乗算アルファでスプライトの描画を開始
    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, context.commonStates.NonPremultiplied());

    // 画面サイズとレイアウト数値の取得
    LayoutMetrics layout = CalculateLayout(context);
    float sw = layout.screenW;
    float sh = layout.screenH;
    float cx = layout.cx;
    float cy = layout.cy;
    float uiScale = layout.uiScale;

    // 画面全体を半透明の黒で塗りつぶす
    DrawRect(0.0f, 0.0f, sw, sh, DirectX::SimpleMath::Color(0.0f, 0.0f, 0.0f, BACKGROUND_ALPHA));

    if (textRenderer)
    {
        if (m_state == State::Main)
        {
            float scaledKnobW = KNOB_WIDTH * uiScale;
            float scaledKnobHalfW = KNOB_HALF_W * uiScale;
            float scaledKnobH = KNOB_HEIGHT * uiScale;
            float knobOffsetY = (scaledKnobH - layout.scaledSliderH) / 2.0f;

            // タイトルテキストの描画
            RECT titleRect = {static_cast<LONG>(cx - layout.scaledBtnW), static_cast<LONG>(cy + TITLE_Y * uiScale),
                              static_cast<LONG>(cx + layout.scaledBtnW),
                              static_cast<LONG>(cy + (TITLE_Y + TITLE_HEIGHT_OFFSET) * uiScale)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"設定", titleRect,
                                           DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Center,
                                           TITLE_TEXT_SCALE);
            // カメラ感度
            textRenderer->DrawString(
                m_spriteBatch.get(), L"カメラ感度",
                DirectX::SimpleMath::Vector2(cx - layout.scaledSliderHalfW, cy + SENS_TEXT_Y * uiScale),
                DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Left, LABEL_TEXT_SCALE);

            DrawRect(cx - layout.scaledSliderHalfW, cy + SENS_SLIDER_Y * uiScale, layout.scaledSliderW,
                     layout.scaledSliderH, DirectX::SimpleMath::Color(0.3f, 0.3f, 0.3f, 1.0f));

            float sensRatio = (GameSettings::GetInstance().cameraSensitivity - SENS_MIN) / SENS_RANGE;
            DrawRect(cx - layout.scaledSliderHalfW + sensRatio * layout.scaledSliderW - scaledKnobHalfW,
                     cy + SENS_SLIDER_Y * uiScale - knobOffsetY, scaledKnobW, scaledKnobH,
                     DirectX::SimpleMath::Color(0.8f, 0.8f, 0.8f, 1.0f));

            // マスター音量
            textRenderer->DrawString(
                m_spriteBatch.get(), L"マスター音量",
                DirectX::SimpleMath::Vector2(cx - layout.scaledSliderHalfW, cy + VOL_TEXT_Y * uiScale),
                DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Left, LABEL_TEXT_SCALE);

            DrawRect(cx - layout.scaledSliderHalfW, cy + VOL_SLIDER_Y * uiScale, layout.scaledSliderW,
                     layout.scaledSliderH, DirectX::SimpleMath::Color(0.3f, 0.3f, 0.3f, 1.0f));

            float volRatio = GameSettings::GetInstance().masterVolume;
            DrawRect(cx - layout.scaledSliderHalfW + volRatio * layout.scaledSliderW - scaledKnobHalfW,
                     cy + VOL_SLIDER_Y * uiScale - knobOffsetY, scaledKnobW, scaledKnobH,
                     DirectX::SimpleMath::Color(0.8f, 0.8f, 0.8f, 1.0f));

            // 閉じるボタン
            DrawRect(cx - layout.scaledBtnHalfW, cy + CLOSE_BTN_Y * uiScale, layout.scaledBtnW, layout.scaledBtnH,
                     DirectX::SimpleMath::Color(0.4f, 0.4f, 0.4f, 1.0f));
            RECT closeRect = {static_cast<LONG>(cx - layout.scaledBtnHalfW),
                              static_cast<LONG>(cy + CLOSE_BTN_Y * uiScale),
                              static_cast<LONG>(cx + layout.scaledBtnHalfW),
                              static_cast<LONG>(cy + (CLOSE_BTN_Y * uiScale) + layout.scaledBtnH)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"閉じる", closeRect,
                                           DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Center,
                                           BTN_TEXT_SCALE);

            // タイトルへ戻るボタン
            if (inGame)
            {
                DrawRect(cx - layout.scaledBtnHalfW, cy + TITLE_BTN_Y * uiScale, layout.scaledBtnW, layout.scaledBtnH,
                         DirectX::SimpleMath::Color(0.6f, 0.2f, 0.2f, 1.0f));
                RECT titleR = {static_cast<LONG>(cx - layout.scaledBtnHalfW),
                               static_cast<LONG>(cy + TITLE_BTN_Y * uiScale),
                               static_cast<LONG>(cx + layout.scaledBtnHalfW),
                               static_cast<LONG>(cy + (TITLE_BTN_Y * uiScale) + layout.scaledBtnH)};
                textRenderer->DrawStringInRect(m_spriteBatch.get(), L"タイトルに戻る", titleR,
                                               DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f),
                                               TextAlignment::Center, LABEL_TEXT_SCALE);
            }
        }
        else if (m_state == State::ConfirmTitle)
        {
            float confirmBtnW = CONFIRM_BTN_WIDTH * uiScale;
            float confirmBtnH = CONFIRM_BTN_HEIGHT * uiScale;
            float confirmMsgBoxHalfW = CONFIRM_MSG_BOX_HALF_W * uiScale;

            // 確認メッセージの描画
            RECT msgRect = {static_cast<LONG>(cx - confirmMsgBoxHalfW), static_cast<LONG>(cy + CONFIRM_MSG_Y * uiScale),
                            static_cast<LONG>(cx + confirmMsgBoxHalfW), static_cast<LONG>(cy)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"タイトルに戻りますか?\n今回の探索結果は失われます。",
                                           msgRect, DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f),
                                           TextAlignment::Center, BTN_TEXT_SCALE);

            // YESボタン
            DrawRect(cx + CONFIRM_YES_X * uiScale, cy + CONFIRM_BTN_Y * uiScale, confirmBtnW, confirmBtnH,
                     DirectX::SimpleMath::Color(0.6f, 0.2f, 0.2f, 1.0f));
            RECT yesRect = {static_cast<LONG>(cx + CONFIRM_YES_X * uiScale),
                            static_cast<LONG>(cy + CONFIRM_BTN_Y * uiScale),
                            static_cast<LONG>(cx + (CONFIRM_YES_X * uiScale) + confirmBtnW),
                            static_cast<LONG>(cy + (CONFIRM_BTN_Y * uiScale) + confirmBtnH)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"はい", yesRect,
                                           DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Center,
                                           CONFIRM_BTN_TEXT_SCALE);

            // NOボタン
            DrawRect(cx + CONFIRM_NO_X * uiScale, cy + CONFIRM_BTN_Y * uiScale, confirmBtnW, confirmBtnH,
                     DirectX::SimpleMath::Color(0.4f, 0.4f, 0.4f, 1.0f));
            RECT noRect = {static_cast<LONG>(cx + CONFIRM_NO_X * uiScale),
                           static_cast<LONG>(cy + CONFIRM_BTN_Y * uiScale),
                           static_cast<LONG>(cx + (CONFIRM_NO_X * uiScale) + confirmBtnW),
                           static_cast<LONG>(cy + (CONFIRM_BTN_Y * uiScale) + confirmBtnH)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"いいえ", noRect,
                                           DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Center,
                                           CONFIRM_BTN_TEXT_SCALE);
        }
    }

    // スプライトの描画を終了し、実際に画面に書き込む
    m_spriteBatch->End();
}

/**
 * @brief 指定した座標とサイズで単色の矩形を描画する
 *
 * @param x 左上のX座標
 * @param y 左上のY座標
 * @param w 矩形の幅
 * @param h 矩形の高さ
 * @param color 塗りつぶす色
 */
void SettingsUI::DrawRect(float x, float y, float w, float h, DirectX::SimpleMath::Color color)
{
    // 座標を整数にキャストしてRECT構造体を作成する
    RECT rect = {static_cast<LONG>(x), static_cast<LONG>(y), static_cast<LONG>(x + w), static_cast<LONG>(y + h)};

    // テクスチャを指定されたサイズに引き伸ばし、指定色を乗算して描画する
    m_spriteBatch->Draw(m_whiteTexture.Get(), rect, color);
}