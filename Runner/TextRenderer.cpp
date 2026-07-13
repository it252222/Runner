#include "pch.h"
#include "TextRenderer.h"
#include <stdarg.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;

TextRenderer::TextRenderer()
{
}

void TextRenderer::Initialize(ID3D11Device* device, const wchar_t* fontPath)
{
    m_font = std::make_unique<SpriteFont>(device, fontPath);
}

void TextRenderer::DrawString(SpriteBatch* spriteBatch, const wchar_t* text, Vector2 position, Color color,
                              TextAlignment alignment, float scale)
{
    if (!m_font || !text)
        return;

    Vector2 origin = Vector2::Zero;
    if (alignment != TextAlignment::Left)
    {
        // ★修正: 一度 Vector2 型の変数で受け取ることで安全に .x にアクセスできる
        Vector2 size = m_font->MeasureString(text);
        if (alignment == TextAlignment::Center)
            origin = Vector2(size.x / 2.0f, 0.0f);
        else if (alignment == TextAlignment::Right)
            origin = Vector2(size.x, 0.0f);
    }

    // スケールを適用して描画
    m_font->DrawString(spriteBatch, text, position, color, 0.0f, origin, scale);
}

void TextRenderer::DrawFormatString(SpriteBatch* spriteBatch, Vector2 position, Color color, TextAlignment alignment,
                                    float scale, const wchar_t* format, ...)
{
    if (!m_font || !format)
        return;

    wchar_t buffer[256];
    va_list args;
    va_start(args, format);
    _vsnwprintf_s(buffer, 256, _TRUNCATE, format, args);
    va_end(args);

    DrawString(spriteBatch, buffer, position, color, alignment, scale);
}

void TextRenderer::DrawStringInRect(SpriteBatch* spriteBatch, const wchar_t* text, const RECT& rect, Color color,
                                    TextAlignment alignment, float scale)
{
    if (!m_font || !text)
        return;

    // ★修正: 一度 Vector2 型の変数で受け取る
    Vector2 baseSize = m_font->MeasureString(text);
    Vector2 scaledSize = baseSize * scale; // スケールを掛けた実際の描画サイズ
    Vector2 pos;

    // Y座標は常に矩形の中央に配置
    pos.y = rect.top + (rect.bottom - rect.top - scaledSize.y) / 2.0f;

    if (alignment == TextAlignment::Left)
        pos.x = static_cast<float>(rect.left) + 10.0f; // 左に少し余白
    else if (alignment == TextAlignment::Center)
        pos.x = rect.left + (rect.right - rect.left) / 2.0f;
    else if (alignment == TextAlignment::Right)
        pos.x = static_cast<float>(rect.right) - 10.0f; // 右に少し余白

    // origin（中心点）はスケール適用前の元サイズで指定する必要がある
    Vector2 origin = Vector2::Zero;
    if (alignment == TextAlignment::Center)
        origin.x = baseSize.x / 2.0f;
    if (alignment == TextAlignment::Right)
        origin.x = baseSize.x;

    m_font->DrawString(spriteBatch, text, pos, color, 0.0f, origin, scale);
}