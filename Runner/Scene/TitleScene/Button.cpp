#include "pch.h"
#include "Button.h"
#include <algorithm>

using namespace DirectX;
using namespace DirectX::SimpleMath;

/**
 * @brief Buttonクラスのコンストラクタ。内部変数を初期化します。
 */
Button::Button() : m_rect{0, 0, 0, 0}, m_isSelected(false), m_animProgress(0.0f)
{
}

/**
 * @brief ボタンの座標と表示するテキストを初期化します。
 * @param rect ボタンの当たり判定と描画領域を示す矩形
 * @param text ボタンに表示する文字列
 */
void Button::Initialize(const RECT& rect, const std::wstring& text)
{
    m_rect = rect;
    m_text = text;
}

/**
 * @brief ボタンのアニメーション状態を更新します。
 * @param context ゲーム全体の共有データ
 */
void Button::Update(GameContext& context)
{
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    // 選択状態に応じてアニメーション進行度（0.0f ～ 1.0f）を滑らかに増減させる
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
 * @brief 指定した座標がボタンの領域内に含まれているかを判定します。
 * @param x 判定するX座標（マウスカーソルなど）
 * @param y 判定するY座標
 * @return 領域内であれば true
 */
bool Button::Contains(int x, int y) const
{
    return (x >= m_rect.left && x <= m_rect.right && y >= m_rect.top && y <= m_rect.bottom);
}

/**
 * @brief レイヤー1: ベースとなるグレーの背景を描画します。
 * @param spriteBatch 描画用スプライトバッチ
 * @param blankTexture 単色描画用の白テクスチャ
 */
void Button::RenderBase(SpriteBatch* spriteBatch, ID3D11ShaderResourceView* blankTexture)
{
    if (!blankTexture)
        return;

    float width = static_cast<float>(m_rect.right - m_rect.left);
    float height = static_cast<float>(m_rect.bottom - m_rect.top);

    Vector2 basePos(static_cast<float>(m_rect.left), static_cast<float>(m_rect.top));
    Vector2 baseScale(width, height);

    // ベース背景色（明るいグレー）
    Color grayColor(0.6f, 0.6f, 0.6f, 1.0f);
    spriteBatch->Draw(blankTexture, basePos, nullptr, grayColor, 0.0f, Vector2::Zero, baseScale);
}

/**
 * @brief レイヤー3: 選択時に右から左へ伸びてくる水色のハイライトを描画します。
 * @param spriteBatch 描画用スプライトバッチ
 * @param blankTexture 単色描画用の白テクスチャ
 */
void Button::RenderHighlight(SpriteBatch* spriteBatch, ID3D11ShaderResourceView* blankTexture)
{
    if (!blankTexture)
        return;

    float width = static_cast<float>(m_rect.right - m_rect.left);
    float height = static_cast<float>(m_rect.bottom - m_rect.top);

    // アニメーションが進行している場合のみハイライトを描画する
    if (m_animProgress > 0.0f)
    {
        // 進行度に応じて幅を計算し、右端を起点にして左へ伸ばす
        float currentWidth = width * m_animProgress;
        float currentLeft = m_rect.right - currentWidth;

        Vector2 animPos(currentLeft, static_cast<float>(m_rect.top));
        Vector2 animScale(currentWidth, height);

        // ハイライト色（斜めの帯と同じ鮮やかな水色）
        Color cyanColor(0.0f, 0.85f, 1.0f, 1.0f);

        spriteBatch->Draw(blankTexture, animPos, nullptr, cyanColor, 0.0f, Vector2::Zero, animScale);
    }
}

/**
 * @brief レイヤー4: 最前面にボタンのテキストを描画します。
 * @param spriteBatch 描画用スプライトバッチ
 * @param textRenderer テキスト描画クラス
 */
void Button::RenderText(SpriteBatch* spriteBatch, TextRenderer* textRenderer)
{
    if (!textRenderer)
        return;

    // 選択時は背景が水色になるため、視認性を上げるために文字を黒（濃いグレー）に反転させる
    Color textColor = m_isSelected ? Color(0.1f, 0.1f, 0.1f, 1.0f) : Color(0.9f, 0.9f, 0.9f, 1.0f);

    // テキストが左端に寄りすぎないよう、パディングを加えて描画矩形をずらす
    RECT textRect = m_rect;
    textRect.left += TEXT_PADDING_LEFT;

    // 左寄せで描画
    textRenderer->DrawStringInRect(spriteBatch, m_text.c_str(), textRect, textColor, TextAlignment::Left);
}