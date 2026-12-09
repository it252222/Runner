#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
#include <SimpleMath.h>
#include <SpriteBatch.h>
#include <string>

// アニメーション付きボタンクラス
class Button
{
private:
    // レイアウト定数
    static constexpr float ANIMATION_SPEED = 10.0f; // アニメーション速度
    static constexpr int TEXT_PADDING_LEFT = 30;    // 左側パディング

    // 色定義
    static inline const DirectX::SimpleMath::Color BASE_COLOR =
        DirectX::SimpleMath::Color(0.6f, 0.6f, 0.6f, 1.0f); // ベース背景色
    static inline const DirectX::SimpleMath::Color HIGHLIGHT_COLOR =
        DirectX::SimpleMath::Color(0.0f, 0.85f, 1.0f, 1.0f); // ハイライト色
    static inline const DirectX::SimpleMath::Color SELECTED_TEXT_COLOR =
        DirectX::SimpleMath::Color(0.1f, 0.1f, 0.1f, 1.0f); // 選択時文字色
    static inline const DirectX::SimpleMath::Color NORMAL_TEXT_COLOR =
        DirectX::SimpleMath::Color(0.9f, 0.9f, 0.9f, 1.0f); // 通常時文字色

public:
    Button();

    void Initialize(const RECT& rect, const std::wstring& text);
    void Update(GameContext& context);
    void RenderBase(DirectX::SpriteBatch* spriteBatch, ID3D11ShaderResourceView* blankTexture) const;
    void RenderHighlight(DirectX::SpriteBatch* spriteBatch, ID3D11ShaderResourceView* blankTexture) const;
    void RenderText(DirectX::SpriteBatch* spriteBatch, TextRenderer* textRenderer) const;

    void SetSelected(bool selected)
    {
        m_isSelected = selected;
    }

    bool IsSelected() const
    {
        return m_isSelected;
    }

    bool Contains(int x, int y) const;

    RECT GetRect() const
    {
        return m_rect;
    }

    void SetRect(const RECT& rect)
    {
        m_rect = rect;
    }

    const std::wstring& GetText() const
    {
        return m_text;
    }

    // 文字の大きさを変更するセッターとゲッターマン
    void SetScale(float scale)
    {
        m_scale = scale;
    }
    float GetScale() const
    {
        return m_scale;
    }

private:
    RECT m_rect;         // ボタン矩形領域
    std::wstring m_text; // ボタン文字列

    bool m_isSelected;    // 選択状態フラグ
    float m_animProgress; // アニメーション進行度
    float m_scale = 1.0f; // ボタンの描画スケール
};