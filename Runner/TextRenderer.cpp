#include "pch.h"
#include "TextRenderer.h"
#include <cstdarg>

// 画面サイズに応じた文字の拡大率（SetScreenSizeが呼ばれるまでは等倍）
float TextRenderer::s_uiScale = 1.0f;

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
    m_font = std::make_unique<DirectX::SpriteFont>(device, fontFilePath);
}

/**
 * @brief 画面サイズに合わせて文字の拡大率を更新する
 *
 * @param width 描画解像度の幅
 * @param height 描画解像度の高さ
 */
void TextRenderer::SetScreenSize(float width, float height)
{
    // 最小化中などで画面サイズが0になった場合は、直前の拡大率を維持する
    if (width <= 0.0f || height <= 0.0f)
        return;

    // 基準解像度に対する拡大率を計算する
    float scaleX = width / REFERENCE_WIDTH;
    float scaleY = height / REFERENCE_HEIGHT;
    float scale = (scaleX < scaleY) ? scaleX : scaleY;

    // 最小の拡大率を設定する
    if (scale < MIN_UI_SCALE)
    {
        scale = MIN_UI_SCALE;
    }

    s_uiScale = scale;
}

/**
 * @brief 現在の文字の拡大率を取得する
 *
 * @return 画面サイズに応じた拡大率（基準解像度のとき1.0）
 */
float TextRenderer::GetUiScale()
{
    return s_uiScale;
}

/**
 * @brief
 * 画面上の指定座標に文字列を描画するscaleは基準解像度での大きさとして扱い、画面サイズに応じた拡大率を掛けて描画する
 *
 * @param spriteBatch スプライトバッチ
 * @param text 描画文字列
 * @param position 描画座標
 * @param color 文字色
 * @param alignment 整列方向
 * @param scale スケール
 */
void TextRenderer::DrawString(DirectX::SpriteBatch* spriteBatch, const wchar_t* text,
                              DirectX::SimpleMath::Vector2 position, DirectX::SimpleMath::Color color,
                              TextAlignment alignment, float scale)
{
    if (!m_font || !spriteBatch || !text || text[0] == L'\0')
        return;

    // 基準解像度での大きさに、画面サイズ連動の拡大率を掛けた実際の描画スケール
    float finalScale = scale * s_uiScale;

    DirectX::SimpleMath::Vector2 origin = DirectX::SimpleMath::Vector2::Zero;

    // 整列方向に応じて描画の原点を調整する
    if (alignment != TextAlignment::Left)
    {
        // 文字列のサイズを取得して原点を計算する
        DirectX::SimpleMath::Vector2 textSize = m_font->MeasureString(text);
        if (alignment == TextAlignment::Center)
        {
            origin.x = textSize.x * 0.5f;
        }
        else if (alignment == TextAlignment::Right)
        {
            origin.x = textSize.x;
        }
    }

    // finalScale は一番最後の引数だけで適用されます
    m_font->DrawString(spriteBatch, text, position, color, 0.0f, origin, finalScale);
}

/**
 * @brief UTF-8の文字列(std::string)を受け取り、UTF-16に変換して描画する
 *
 * @param spriteBatch スプライトバッチ
 * @param utf8Text string描画文字列
 * @param position 描画座標
 * @param color 文字色
 * @param alignment 整列方向
 * @param scale スケール
 */
void TextRenderer::DrawString(DirectX::SpriteBatch* spriteBatch, const std::string& utf8Text,
                              DirectX::SimpleMath::Vector2 position, DirectX::SimpleMath::Color color,
                              TextAlignment alignment, float scale)
{
    // デバイスやスプライトバッチが初期化されていない場合は描画しない
    if (!m_font || !spriteBatch || utf8Text.empty())
        return;

    // stringからwstringへの変換に必要なバッファサイズを計算
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, utf8Text.data(), static_cast<int>(utf8Text.size()), nullptr, 0);
    if (size_needed <= 0)
        return;

    // wstringに変換
    std::wstring utf16Text(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8Text.data(), static_cast<int>(utf8Text.size()), utf16Text.data(), size_needed);

    // 既存の wchar_t 版 DrawString を呼び出して実際の描画を行う
    DrawString(spriteBatch, utf16Text.c_str(), position, color, alignment, scale);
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
void TextRenderer::DrawStringInRect(DirectX::SpriteBatch* spriteBatch, const wchar_t* text, const RECT& rect,
                                    DirectX::SimpleMath::Color color, TextAlignment alignment, float scale)
{
    // デバイスやスプライトバッチが初期化されていない場合は描画しない
    if (!m_font || !spriteBatch || !text || text[0] == L'\0')
        return;

    // 矩形の左上座標を基準に描画位置を設定
    DirectX::SimpleMath::Vector2 position(static_cast<float>(rect.left), static_cast<float>(rect.top));

    // 整列方向に応じて描画位置を調整する
    if (alignment == TextAlignment::Center)
    {
        position.x += static_cast<float>(rect.right - rect.left) * 0.5f;
    }
    else if (alignment == TextAlignment::Right)
    {
        position.x = static_cast<float>(rect.right);
    }
    // 左揃えの場合は position.x はそのまま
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
void TextRenderer::DrawFormatString(DirectX::SpriteBatch* spriteBatch, DirectX::SimpleMath::Vector2 position,
                                    DirectX::SimpleMath::Color color, TextAlignment alignment, float scale,
                                    const wchar_t* format, ...)
{
    if (!m_font || !spriteBatch || !format)
        return;

    // 可変引数を使って書式付き文字列を作成する
    wchar_t buffer[TEXT_BUFFER_SIZE];
    va_list args;
    va_start(args, format);
    vswprintf_s(buffer, TEXT_BUFFER_SIZE, format, args);
    va_end(args);

    // 作成した文字列を描画する
    DrawString(spriteBatch, buffer, position, color, alignment, scale);
}