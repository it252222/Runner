#include "pch.h"
#include "TextRenderer.h"
#include <vector>
#include <cstdarg>

using namespace DirectX;
using namespace DirectX::SimpleMath;

TextRenderer::TextRenderer()
{
}

/**
 * @brief 初期化処理
 * 
 * @param device Direct3Dデバイス
 * @param fontFilePath フォントファイルパス
 */
void TextRenderer::Initialize(ID3D11Device* device, const wchar_t* fontFilePath)
{
    m_font = std::make_unique<SpriteFont>(device, fontFilePath);
}

/**
 * @brief 画面上の指定座標に文字列を描画する
 * 
 * @param spriteBatch スプライトバッチ
 * @param text 描画文字列
 * @param position 描画座標
 * @param color 文字色
 * @param alignment 整列方向
 * @param scale スケール
 */
void TextRenderer::DrawString(SpriteBatch* spriteBatch, const wchar_t* text, Vector2 position, Color color,
                              TextAlignment alignment, float scale)
{
    if (!m_font || !spriteBatch)
        return;

    Vector2 origin = Vector2::Zero;

    // 整列方向に応じて描画の原点（Origin）を調整する
    if (alignment != TextAlignment::Left)
    {
        Vector2 textSize = m_font->MeasureString(text);
        if (alignment == TextAlignment::Center)
        {
            origin.x = (textSize.x * scale) / 2.0f;
        }
        else if (alignment == TextAlignment::Right)
        {
            origin.x = textSize.x * scale;
        }
    }

    m_font->DrawString(spriteBatch, text, position, color, 0.0f, origin, scale);
}

/**
 * @brief 矩形領域内に文字列を描画する
 * 
 * @param spriteBatch スプライトバッチ
 * @param text 描画文字列
 * @param rect 矩形領域
 * @param color 文字色
 * @param alignment 整列方向
 * @param scale スケール
 */
void TextRenderer::DrawStringInRect(SpriteBatch* spriteBatch, const wchar_t* text, const RECT& rect, Color color,
                                    TextAlignment alignment, float scale)
{
    if (!m_font || !spriteBatch)
        return;

    float x = static_cast<float>(rect.left);
    float y = static_cast<float>(rect.top);
    float width = static_cast<float>(rect.right - rect.left);

    Vector2 position(x, y);

    if (alignment == TextAlignment::Center)
    {
        position.x = x + width / 2.0f;
    }
    else if (alignment == TextAlignment::Right)
    {
        position.x = x + width;
    }

    DrawString(spriteBatch, text, position, color, alignment, scale);
}

/**
 * @brief 書式指定付きで文字列を描画する
 * 
 * @param spriteBatch スプライトバッチ
 * @param position 描画座標
 * @param color 文字色
 * @param alignment 整列方向
 * @param scale スケール
 * @param format 書式指定文字列
 */
void TextRenderer::DrawFormatString(SpriteBatch* spriteBatch, Vector2 position, Color color, TextAlignment alignment,
                                    float scale, const wchar_t* format, ...)
{
    wchar_t buffer[512];
    va_list args;
    va_start(args, format);
    vswprintf_s(buffer, format, args);
    va_end(args);

    DrawString(spriteBatch, buffer, position, color, alignment, scale);
}