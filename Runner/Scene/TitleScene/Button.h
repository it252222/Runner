#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
#include <SimpleMath.h>
#include <SpriteBatch.h>
#include <string>

class Button
{
public:
    Button();
    void Initialize(const RECT& rect, const std::wstring& text);
    void Update(GameContext& context);
    void Render(DirectX::SpriteBatch* spriteBatch, TextRenderer* textRenderer, ID3D11ShaderResourceView* blankTexture);

    bool IsClicked() const
    {
        return m_isClicked;
    }
    void SetText(const std::wstring& text)
    {
        m_text = text;
    }

private:
    RECT m_rect;
    std::wstring m_text;
    bool m_isHovered;
    bool m_isClicked;
    bool m_prevLeftButton;
};