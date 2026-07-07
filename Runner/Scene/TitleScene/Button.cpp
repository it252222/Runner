#include "pch.h"
#include "Button.h"
#include <Mouse.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;

Button::Button() : m_rect{0, 0, 0, 0}, m_isHovered(false), m_isClicked(false), m_prevLeftButton(false)
{
}

void Button::Initialize(const RECT& rect, const std::wstring& text)
{
    m_rect = rect;
    m_text = text;
}

void Button::Update(GameContext& context)
{
    auto mouseState = Mouse::Get().GetState();

    // マウスカーソルがボタンの矩形内にあるか判定
    if (mouseState.x >= m_rect.left && mouseState.x <= m_rect.right && mouseState.y >= m_rect.top &&
        mouseState.y <= m_rect.bottom)
    {
        m_isHovered = true;
        // マウスが「押された瞬間」だけを判定
        if (mouseState.leftButton && !m_prevLeftButton)
            m_isClicked = true;
        else
            m_isClicked = false;
    }
    else
    {
        m_isHovered = false;
        m_isClicked = false;
    }

    m_prevLeftButton = mouseState.leftButton;
}

void Button::Render(SpriteBatch* spriteBatch, TextRenderer* textRenderer, ID3D11ShaderResourceView* blankTexture)
{
    // ホバー状態で背景色を変える
    Color bgColor = m_isHovered ? Color(0.4f, 0.4f, 0.4f, 1.0f) : Color(0.15f, 0.15f, 0.15f, 1.0f);

    Vector2 pos(static_cast<float>(m_rect.left), static_cast<float>(m_rect.top));
    Vector2 scale(static_cast<float>(m_rect.right - m_rect.left), static_cast<float>(m_rect.bottom - m_rect.top));

    if (blankTexture)
    {
        spriteBatch->Draw(blankTexture, pos, nullptr, bgColor, 0.0f, Vector2::Zero, scale);
    }

    if (textRenderer)
    {
        // ★変換エラーを防ぐため、明示的にColor(R,G,B,A)で色を指定する
        Color textColor = m_isHovered ? Color(1.0f, 1.0f, 0.0f, 1.0f) : Color(1.0f, 1.0f, 1.0f, 1.0f);
        textRenderer->DrawStringInRect(spriteBatch, m_text.c_str(), m_rect, textColor, TextAlignment::Center);
    }
}