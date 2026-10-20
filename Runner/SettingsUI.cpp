#include "pch.h"
#include "SettingsUI.h"
#include "GameSettings.h"
#include "AudioManager.h"
#include <Mouse.h>
#include "InputManager.h"

using namespace DirectX;
using namespace DirectX::SimpleMath;

/**
 * @brief コンストラクタ。
 */
SettingsUI::SettingsUI()
{
}

/**
 * @brief UI描画用のテクスチャやリソースを初期化します。
 * @param context ゲームコンテキスト
 */
void SettingsUI::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    m_spriteBatch = std::make_unique<SpriteBatch>(deviceContext);

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = WHITE_TEXTURE_DIMENSION;
    desc.Height = WHITE_TEXTURE_DIMENSION;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    uint32_t color = WHITE_TEXTURE_COLOR_VAL;
    D3D11_SUBRESOURCE_DATA initData = {&color, sizeof(uint32_t), 0};
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    device->CreateTexture2D(&desc, &initData, texture.GetAddressOf());
    device->CreateShaderResourceView(texture.Get(), nullptr, m_whiteTexture.GetAddressOf());

    ResetState();
}

/**
 * @brief 設定画面を開いた際に、画面状態やマウスのクリック判定を初期化します。
 */
void SettingsUI::ResetState()
{
    m_state = State::Main;
    m_prevLeftButton = InputManager::GetInstance().GetMouseState().leftButton;

    // 画面を開いた瞬間にマウスボタンが押されていたら、直後の「離す」操作を1回無視する
    m_ignoreNextRelease = m_prevLeftButton;
}

/**
 * @brief マウス入力を受け取り、スライダーの調整やボタンのクリック判定を行う
 * 
 * @param context ゲームコンテキスト
 * @param inGame ゲーム中かどうかのフラグ
 * 
 * @return ユーザーの操作結果
 */
SettingsUI::Result SettingsUI::Update(GameContext& context, bool inGame)
{
    auto mouseState = InputManager::GetInstance().GetMouseState();
    bool isLeftPressed = mouseState.leftButton;
    bool isLeftReleased = !isLeftPressed && m_prevLeftButton;

    if (isLeftReleased && m_ignoreNextRelease)
    {
        m_ignoreNextRelease = false;
        isLeftReleased = false;
    }

    HWND hwnd = context.deviceResources.GetWindow();
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);
    float clientW = static_cast<float>(clientRect.right - clientRect.left);
    float clientH = static_cast<float>(clientRect.bottom - clientRect.top);
    auto size = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(size.right - size.left);
    float screenH = static_cast<float>(size.bottom - size.top);

    float mouseX = static_cast<float>(mouseState.x) * (screenW / clientW);
    float mouseY = static_cast<float>(mouseState.y) * (screenH / clientH);

    Result res = Result::None;
    float cx = screenW / 2.0f;
    float cy = screenH / 2.0f;

    if (m_state == State::Main)
    {
        if (isLeftPressed)
        {
            if (mouseX >= cx - SLIDER_HALF_W && mouseX <= cx + SLIDER_HALF_W &&
                mouseY >= cy + SENS_SLIDER_Y - SLIDER_HIT_PAD &&
                mouseY <= cy + SENS_SLIDER_Y + SLIDER_HEIGHT + SLIDER_HIT_PAD)
            {
                float val = (mouseX - (cx - SLIDER_HALF_W)) / SLIDER_WIDTH;
                GameSettings::GetInstance().cameraSensitivity = SENS_MIN + val * SENS_RANGE;
            }

            if (mouseX >= cx - SLIDER_HALF_W && mouseX <= cx + SLIDER_HALF_W &&
                mouseY >= cy + VOL_SLIDER_Y - SLIDER_HIT_PAD &&
                mouseY <= cy + VOL_SLIDER_Y + SLIDER_HEIGHT + SLIDER_HIT_PAD)
            {
                float val = (mouseX - (cx - SLIDER_HALF_W)) / SLIDER_WIDTH;
                GameSettings::GetInstance().masterVolume = val;
                AudioManager::GetInstance().ApplyMasterVolume();
            }
        }

        if (isLeftReleased)
        {
            if (mouseX >= cx - BUTTON_HALF_W && mouseX <= cx + BUTTON_HALF_W && mouseY >= cy + CLOSE_BTN_Y &&
                mouseY <= cy + CLOSE_BTN_Y + BUTTON_HEIGHT)
            {
                res = Result::Close;
            }

            if (inGame && mouseX >= cx - BUTTON_HALF_W && mouseX <= cx + BUTTON_HALF_W && mouseY >= cy + TITLE_BTN_Y &&
                mouseY <= cy + TITLE_BTN_Y + BUTTON_HEIGHT)
            {
                m_state = State::ConfirmTitle;
            }
        }
    }
    else if (m_state == State::ConfirmTitle)
    {
        if (isLeftReleased)
        {
            if (mouseX >= cx + CONFIRM_YES_X && mouseX <= cx + CONFIRM_YES_X + CONFIRM_BTN_WIDTH &&
                mouseY >= cy + CONFIRM_BTN_Y && mouseY <= cy + CONFIRM_BTN_Y + CONFIRM_BTN_HEIGHT)
            {
                res = Result::ReturnToTitle;
            }
            else if (mouseX >= cx + CONFIRM_NO_X && mouseX <= cx + CONFIRM_NO_X + CONFIRM_BTN_WIDTH &&
                     mouseY >= cy + CONFIRM_BTN_Y && mouseY <= cy + CONFIRM_BTN_Y + CONFIRM_BTN_HEIGHT)
            {
                m_state = State::Main;
            }
        }
    }

    m_prevLeftButton = isLeftPressed;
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
    m_spriteBatch->Begin(SpriteSortMode_Deferred, context.commonStates.NonPremultiplied());

    auto size = context.deviceResources.GetOutputSize();
    float sw = static_cast<float>(size.right - size.left);
    float sh = static_cast<float>(size.bottom - size.top);
    float cx = sw / 2.0f;
    float cy = sh / 2.0f;

    DrawRect(0.0f, 0.0f, sw, sh, Color(0.0f, 0.0f, 0.0f, BACKGROUND_ALPHA));

    if (textRenderer)
    {
        if (m_state == State::Main)
        {
            RECT titleRect = {(LONG)(cx - BUTTON_WIDTH), (LONG)(cy + TITLE_Y), (LONG)(cx + BUTTON_WIDTH),
                              (LONG)(cy + TITLE_Y + TITLE_HEIGHT_OFFSET)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"SETTINGS", titleRect, Color(1.0f, 1.0f, 1.0f, 1.0f),
                                           TextAlignment::Center, TITLE_TEXT_SCALE);

            textRenderer->DrawString(m_spriteBatch.get(), L"Camera Sensitivity",
                                     Vector2(cx - SLIDER_HALF_W, cy + SENS_TEXT_Y), Color(1.0f, 1.0f, 1.0f, 1.0f),
                                     TextAlignment::Left, LABEL_TEXT_SCALE);
            DrawRect(cx - SLIDER_HALF_W, cy + SENS_SLIDER_Y, SLIDER_WIDTH, SLIDER_HEIGHT,
                     Color(0.3f, 0.3f, 0.3f, 1.0f));
            float sensRatio = (GameSettings::GetInstance().cameraSensitivity - SENS_MIN) / SENS_RANGE;
            DrawRect(cx - SLIDER_HALF_W + sensRatio * SLIDER_WIDTH - KNOB_HALF_W,
                     cy + SENS_SLIDER_Y - (KNOB_HEIGHT - SLIDER_HEIGHT) / 2.0f, KNOB_WIDTH, KNOB_HEIGHT,
                     Color(0.8f, 0.8f, 0.8f, 1.0f));

            textRenderer->DrawString(m_spriteBatch.get(), L"Master Volume",
                                     Vector2(cx - SLIDER_HALF_W, cy + VOL_TEXT_Y), Color(1.0f, 1.0f, 1.0f, 1.0f),
                                     TextAlignment::Left, LABEL_TEXT_SCALE);
            DrawRect(cx - SLIDER_HALF_W, cy + VOL_SLIDER_Y, SLIDER_WIDTH, SLIDER_HEIGHT, Color(0.3f, 0.3f, 0.3f, 1.0f));
            float volRatio = GameSettings::GetInstance().masterVolume;
            DrawRect(cx - SLIDER_HALF_W + volRatio * SLIDER_WIDTH - KNOB_HALF_W,
                     cy + VOL_SLIDER_Y - (KNOB_HEIGHT - SLIDER_HEIGHT) / 2.0f, KNOB_WIDTH, KNOB_HEIGHT,
                     Color(0.8f, 0.8f, 0.8f, 1.0f));

            DrawRect(cx - BUTTON_HALF_W, cy + CLOSE_BTN_Y, BUTTON_WIDTH, BUTTON_HEIGHT, Color(0.4f, 0.4f, 0.4f, 1.0f));
            RECT closeRect = {(LONG)(cx - BUTTON_HALF_W), (LONG)(cy + CLOSE_BTN_Y), (LONG)(cx + BUTTON_HALF_W),
                              (LONG)(cy + CLOSE_BTN_Y + BUTTON_HEIGHT)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"Close", closeRect, Color(1.0f, 1.0f, 1.0f, 1.0f),
                                           TextAlignment::Center, BTN_TEXT_SCALE);

            if (inGame)
            {
                DrawRect(cx - BUTTON_HALF_W, cy + TITLE_BTN_Y, BUTTON_WIDTH, BUTTON_HEIGHT,
                         Color(0.6f, 0.2f, 0.2f, 1.0f));
                RECT titleR = {(LONG)(cx - BUTTON_HALF_W), (LONG)(cy + TITLE_BTN_Y), (LONG)(cx + BUTTON_HALF_W),
                               (LONG)(cy + TITLE_BTN_Y + BUTTON_HEIGHT)};
                textRenderer->DrawStringInRect(m_spriteBatch.get(), L"Return to Title", titleR,
                                               Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Center, LABEL_TEXT_SCALE);
            }
        }
        else if (m_state == State::ConfirmTitle)
        {
            RECT msgRect = {(LONG)(cx - CONFIRM_MSG_BOX_HALF_W), (LONG)(cy + CONFIRM_MSG_Y),
                            (LONG)(cx + CONFIRM_MSG_BOX_HALF_W), (LONG)(cy)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"Return to Title?\nUnsaved progress will be lost.",
                                           msgRect, Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Center,
                                           BTN_TEXT_SCALE);

            DrawRect(cx + CONFIRM_YES_X, cy + CONFIRM_BTN_Y, CONFIRM_BTN_WIDTH, CONFIRM_BTN_HEIGHT,
                     Color(0.6f, 0.2f, 0.2f, 1.0f));
            RECT yesRect = {(LONG)(cx + CONFIRM_YES_X), (LONG)(cy + CONFIRM_BTN_Y),
                            (LONG)(cx + CONFIRM_YES_X + CONFIRM_BTN_WIDTH),
                            (LONG)(cy + CONFIRM_BTN_Y + CONFIRM_BTN_HEIGHT)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"Yes", yesRect, Color(1.0f, 1.0f, 1.0f, 1.0f),
                                           TextAlignment::Center, CONFIRM_BTN_TEXT_SCALE);

            DrawRect(cx + CONFIRM_NO_X, cy + CONFIRM_BTN_Y, CONFIRM_BTN_WIDTH, CONFIRM_BTN_HEIGHT,
                     Color(0.4f, 0.4f, 0.4f, 1.0f));
            RECT noRect = {(LONG)(cx + CONFIRM_NO_X), (LONG)(cy + CONFIRM_BTN_Y),
                           (LONG)(cx + CONFIRM_NO_X + CONFIRM_BTN_WIDTH),
                           (LONG)(cy + CONFIRM_BTN_Y + CONFIRM_BTN_HEIGHT)};
            textRenderer->DrawStringInRect(m_spriteBatch.get(), L"No", noRect, Color(1.0f, 1.0f, 1.0f, 1.0f),
                                           TextAlignment::Center, CONFIRM_BTN_TEXT_SCALE);
        }
    }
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
void SettingsUI::DrawRect(float x, float y, float w, float h, Color color)
{
    RECT rect = {static_cast<LONG>(x), static_cast<LONG>(y), static_cast<LONG>(x + w), static_cast<LONG>(y + h)};
    m_spriteBatch->Draw(m_whiteTexture.Get(), rect, color);
}