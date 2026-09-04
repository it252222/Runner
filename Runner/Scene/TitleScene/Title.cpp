#include "pch.h"
#include "Title.h"
#include <Keyboard.h>
#include <Mouse.h>
#include <cmath>
#include <algorithm>

using namespace DirectX;
using namespace DirectX::SimpleMath;

/**
 * @brief タイトル画面の初期化、ボタンの配置計算などを行います。
 * @param context ゲーム全体の共有データ
 * @param textRenderer テキスト描画クラスへのポインタ
 */
void Title::Initialize(GameContext& context, TextRenderer* textRenderer)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<SpriteBatch>(context3D);
    m_states = std::make_unique<CommonStates>(device);

    CreateBlankTexture(device);

    auto outputSize = context.deviceResources.GetOutputSize();
    int screenW = outputSize.right - outputSize.left;
    int screenH = outputSize.bottom - outputSize.top;

    int startY = screenH / 2;
    float rotRad = XMConvertToRadians(BAND_ANGLE_DEG);
    float tanRot = tan(rotRad);

    std::vector<std::wstring> btnNames;
    btnNames.push_back(L"START");
    btnNames.push_back(L"SETTINGS");

#ifdef _DEBUG
    btnNames.push_back(L"EDITOR");
#endif

    btnNames.push_back(L"EXIT");

    for (int i = 0; i < btnNames.size(); ++i)
    {
        float btnCenterY = startY + BUTTON_HEIGHT / 2.0f;
        float dy = btnCenterY - (screenH * BAND_Y_RATIO);
        float bandX = (screenW * BAND_X_RATIO) - (dy * tanRot);

        int rightEdge = static_cast<int>(bandX);
        int startX = rightEdge - BUTTON_WIDTH;

        RECT rect = {startX, startY, rightEdge, startY + BUTTON_HEIGHT};

        Button btn;
        btn.Initialize(rect, btnNames[i]);
        m_buttons.push_back(btn);

        startY += BUTTON_HEIGHT + BUTTON_MARGIN_Y;
    }

    m_selectedIndex = 0;
}

/**
 * @brief キーボード・マウス入力を受け取り、UIの選択状態やアニメーションを更新します。
 * @param context ゲーム全体の共有データ
 */
void Title::Update(GameContext& context)
{
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    if (m_transitionState != TransitionState::None)
    {
        float speed =
            (m_transitionState == TransitionState::FadeToBlack) ? TRANSITION_SPEED_FADE : TRANSITION_SPEED_EXPAND;
        m_transitionProgress += dt * speed;

        if (m_transitionProgress >= 1.0f)
        {
            m_transitionProgress = 0.0f;

            if (m_transitionState == TransitionState::ExpandHorizontal)
                m_transitionState = TransitionState::ExpandVertical;
            else if (m_transitionState == TransitionState::ExpandVertical)
                m_transitionState = TransitionState::FadeToBlack;
            else if (m_transitionState == TransitionState::FadeToBlack)
            {
                std::wstring clickedText = m_buttons[m_clickedIndex].GetText();

                if (clickedText == L"START")
                    m_startClicked = true;
                if (clickedText == L"SETTINGS")
                    m_settingsClicked = true;
                if (clickedText == L"EDITOR")
                    m_editClicked = true;
                if (clickedText == L"EXIT")
                    m_exitClicked = true;
            }
        }
        return;
    }

    auto mouse = Mouse::Get().GetState();

    bool upPressed = (context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::Up) ||
                      context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::W));
    bool downPressed = (context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::Down) ||
                        context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::S));
    bool enterPressed = (context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::Enter) ||
                         context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::Space));

    if (upPressed && !m_prevUp)
    {
        m_selectedIndex--;
        if (m_selectedIndex < 0)
            m_selectedIndex = static_cast<int>(m_buttons.size()) - 1;
    }
    if (downPressed && !m_prevDown)
    {
        m_selectedIndex++;
        if (m_selectedIndex >= static_cast<int>(m_buttons.size()))
            m_selectedIndex = 0;
    }

    HWND hwnd = context.deviceResources.GetWindow();
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);
    float clientW = static_cast<float>(clientRect.right - clientRect.left);
    float clientH = static_cast<float>(clientRect.bottom - clientRect.top);

    auto size = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(size.right - size.left);
    float screenH = static_cast<float>(size.bottom - size.top);

    int mouseX = static_cast<int>(mouse.x * (screenW / clientW));
    int mouseY = static_cast<int>(mouse.y * (screenH / clientH));

    if (mouseY != m_prevMouseY)
    {
        for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i)
        {
            if (m_buttons[i].Contains(mouseX, mouseY))
            {
                m_selectedIndex = i;
                break;
            }
        }
    }

    for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i)
    {
        m_buttons[i].SetSelected(i == m_selectedIndex);
        m_buttons[i].Update(context);
    }

    bool leftClick = mouse.leftButton && !m_prevLeftClick;

    if ((enterPressed && !m_prevEnter) || leftClick)
    {
        bool isClickValid = true;

        if (leftClick && !m_buttons[m_selectedIndex].Contains(mouseX, mouseY))
        {
            isClickValid = false;
        }

        if (isClickValid)
        {
            if (m_buttons[m_selectedIndex].GetText() == L"SETTINGS")
            {
                m_settingsClicked = true;
            }
            else
            {
                m_transitionState = TransitionState::ExpandHorizontal;
                m_transitionProgress = 0.0f;
                m_clickedIndex = m_selectedIndex;
                m_startRect = m_buttons[m_selectedIndex].GetRect();
            }
        }
    }

    m_prevUp = upPressed;
    m_prevDown = downPressed;
    m_prevEnter = enterPressed;
    m_prevLeftClick = mouse.leftButton;
    m_prevMouseY = mouseY;
}

/**
 * @brief 背景、斜め帯、ボタンを適切なレイヤー順で描画します。
 * @param context ゲーム全体の共有データ
 * @param textRenderer ボタン用テキスト描画クラスへのポインタ
 * @param titleTextRenderer タイトルテキスト描画クラスへのポインタ
 */
void Title::Render(GameContext& context, TextRenderer* textRenderer, TextRenderer* titleTextRenderer)
{
    auto outputSize = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(outputSize.right - outputSize.left);
    float screenH = static_cast<float>(outputSize.bottom - outputSize.top);

    m_spriteBatch->Begin(SpriteSortMode_Deferred, m_states->NonPremultiplied());

    for (auto& btn : m_buttons)
    {
        btn.RenderBase(m_spriteBatch.get(), m_blankTexture.Get());
    }

    Vector2 bandPos(screenW * BAND_X_RATIO, screenH * BAND_Y_RATIO);
    Vector2 bandOrigin(0.5f, 0.5f);
    Vector2 bandScale(BAND_WIDTH, screenH * BAND_HEIGHT_RATIO);
    Color bandColor(0.0f, 0.85f, 1.0f, 1.0f);
    float rotation = XMConvertToRadians(BAND_ANGLE_DEG);

    m_spriteBatch->Draw(m_blankTexture.Get(), bandPos, nullptr, bandColor, rotation, bandOrigin, bandScale);

    for (auto& btn : m_buttons)
    {
        btn.RenderHighlight(m_spriteBatch.get(), m_blankTexture.Get());
    }

    if (titleTextRenderer)
    {
        titleTextRenderer->DrawString(m_spriteBatch.get(), L"GREEDY ESCAPE", Vector2(LOGO_POS_X, LOGO_POS_Y),
                                      Color(0.80f, 0.0f, 0.0f, 1.0f), TextAlignment::Left, LOGO_SCALE);
    }

    for (auto& btn : m_buttons)
    {
        btn.RenderText(m_spriteBatch.get(), textRenderer);
    }

    if (m_transitionState != TransitionState::None)
    {
        float p = std::min(m_transitionProgress, 1.0f);
        float easeP = 1.0f - std::pow(1.0f - p, EASE_POWER);

        float left = static_cast<float>(m_startRect.left);
        float right = static_cast<float>(m_startRect.right);
        float top = static_cast<float>(m_startRect.top);
        float bottom = static_cast<float>(m_startRect.bottom);

        if (m_transitionState == TransitionState::ExpandHorizontal)
        {
            left = left + (0.0f - left) * easeP;
            right = right + (screenW - right) * easeP;
        }
        else if (m_transitionState == TransitionState::ExpandVertical ||
                 m_transitionState == TransitionState::FadeToBlack)
        {
            left = 0.0f;
            right = screenW;

            if (m_transitionState == TransitionState::ExpandVertical)
            {
                top = top + (0.0f - top) * easeP;
                bottom = bottom + (screenH - bottom) * easeP;
            }
            else
            {
                top = 0.0f;
                bottom = screenH;
            }
        }

        Vector2 pos(left, top);
        Vector2 scale(right - left, bottom - top);
        Color cyanColor(0.0f, 0.85f, 1.0f, 1.0f);
        m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, cyanColor, 0.0f, Vector2::Zero, scale);

        if (m_transitionState == TransitionState::FadeToBlack)
        {
            Color blackColor(0.0f, 0.0f, 0.0f, p);
            m_spriteBatch->Draw(m_blankTexture.Get(), Vector2::Zero, nullptr, blackColor, 0.0f, Vector2::Zero,
                                Vector2(screenW, screenH));
        }
    }

    m_spriteBatch->End();
}

/**
 * @brief 単色描画用の1x1ピクセルの白テクスチャを生成します。
 * @param device Direct3Dデバイス
 */
void Title::CreateBlankTexture(ID3D11Device* device)
{
    uint32_t pixel = 0xFFFFFFFF;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = 1;
    desc.Height = 1;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {&pixel, sizeof(uint32_t), 0};
    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;

    device->CreateTexture2D(&desc, &initData, tex.GetAddressOf());
    device->CreateShaderResourceView(tex.Get(), nullptr, m_blankTexture.ReleaseAndGetAddressOf());
}