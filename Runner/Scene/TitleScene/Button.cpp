#include "pch.h"
#include "Button.h"
#include <algorithm>

Button::Button() 
    : m_rect{0, 0, 0, 0}
    , m_isSelected(false)
    , m_animProgress(0.0f)
{
}

/**
 * @brief 初期化処理
 * 
 * @param rect ボタン矩形
 * @param text ボタン文字列
 */
void Button::Initialize(const RECT& rect, const std::wstring& text)
{
    m_rect = rect;
    m_text = text;
}

/**
 * @brief 更新処理
 * 
 * @param context ゲームコンテキスト
 */
void Button::Update(GameContext& context)
{
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    // 選択状態に応じてアニメーション進行度を増減
    if (m_isSelected)
    {
        m_animProgress = std::min(m_animProgress + dt * ANIMATION_SPEED, 1.0f);
    }
    else
    {
        m_animProgress = std::max(m_animProgress - dt * ANIMATION_SPEED, 0.0f);
    }
}

/**
 * @brief 指定座標が領域内か判定する
 * 
 * @param x X座標
 * @param y Y座標
 * 
 * @return 領域内の場合はtrue
 */
bool Button::Contains(int x, int y) const
{
    return (x >= m_rect.left && x <= m_rect.right && y >= m_rect.top && y <= m_rect.bottom);
}

/**
 * @brief ベース背景を描画する
 * 
 * @param spriteBatch スプライトバッチ
 * @param blankTexture 白テクスチャ
 */
void Button::RenderBase(DirectX::SpriteBatch* spriteBatch, ID3D11ShaderResourceView* blankTexture)
{
    if (!blankTexture)
        return;

    float width = static_cast<float>(m_rect.right - m_rect.left);
    float height = static_cast<float>(m_rect.bottom - m_rect.top);

    DirectX::SimpleMath::Vector2 basePos(static_cast<float>(m_rect.left), static_cast<float>(m_rect.top));
    DirectX::SimpleMath::Vector2 baseScale(width, height);

    // Colorオブジェクトを直接指定
    spriteBatch->Draw(blankTexture, basePos, nullptr, BASE_COLOR, 0.0f, DirectX::SimpleMath::Vector2::Zero, baseScale);
}

/**
 * @brief ハイライトを描画する
 * 
 * @param spriteBatch スプライトバッチ
 * @param blankTexture 白テクスチャ
 */
void Button::RenderHighlight(DirectX::SpriteBatch* spriteBatch, ID3D11ShaderResourceView* blankTexture)
{
    if (!blankTexture)
        return;

    float width = static_cast<float>(m_rect.right - m_rect.left);
    float height = static_cast<float>(m_rect.bottom - m_rect.top);

    if (m_animProgress > 0.0f)
    {
        float currentWidth = width * m_animProgress;
        float currentLeft = m_rect.right - currentWidth;

        DirectX::SimpleMath::Vector2 animPos(currentLeft, static_cast<float>(m_rect.top));
        DirectX::SimpleMath::Vector2 animScale(currentWidth, height);

        // Colorオブジェクトを直接指定
        spriteBatch->Draw(blankTexture, animPos, nullptr, HIGHLIGHT_COLOR, 0.0f, DirectX::SimpleMath::Vector2::Zero, animScale);
    }
}

/**
 * @brief テキストを描画する
 * 
 * @param spriteBatch スプライトバッチ
 * @param textRenderer テキストレンダラー
 */
void Button::RenderText(DirectX::SpriteBatch* spriteBatch, TextRenderer* textRenderer)
{
    if (!textRenderer)
        return;

    DirectX::SimpleMath::Color textColor = m_isSelected ? SELECTED_TEXT_COLOR : NORMAL_TEXT_COLOR;

    RECT textRect = m_rect;
    // テキストの左余白もスケールに合わせて調整
    textRect.left += static_cast<int>(TEXT_PADDING_LEFT * m_scale);

    textRenderer->DrawStringInRect(spriteBatch, m_text.c_str(), textRect, textColor, TextAlignment::Left, m_scale);
}