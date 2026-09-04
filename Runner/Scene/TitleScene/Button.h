#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
#include <SimpleMath.h>
#include <SpriteBatch.h>
#include <string>

// アニメーション付きのUIボタンクラス
class Button
{
private:
    // アニメーション・UI用の定数
    static constexpr float ANIMATION_SPEED = 10.0f;
    static constexpr int TEXT_PADDING_LEFT = 30;

public:
    // コンストラクタ
    Button();

    // 初期化処理
    void Initialize(const RECT& rect, const std::wstring& text);

    // 更新処理
    void Update(GameContext& context);

    // ベース背景の描画（レイヤー1）
    void RenderBase(DirectX::SpriteBatch* spriteBatch, ID3D11ShaderResourceView* blankTexture);

    // ハイライトの描画（レイヤー3）
    void RenderHighlight(DirectX::SpriteBatch* spriteBatch, ID3D11ShaderResourceView* blankTexture);

    // テキストの描画（レイヤー4）
    void RenderText(DirectX::SpriteBatch* spriteBatch, TextRenderer* textRenderer);

    // 選択状態のセット
    void SetSelected(bool selected)
    {
        m_isSelected = selected;
    }

    // 選択状態の取得
    bool IsSelected() const
    {
        return m_isSelected;
    }

    // マウスカーソルがボタン内にあるか判定
    bool Contains(int x, int y) const;

    // ボタンの矩形を取得する
    RECT GetRect() const
    {
        return m_rect;
    }

    // ★追加: ボタンのテキストを取得する
    const std::wstring& GetText() const
    {
        return m_text;
    }

private:
    RECT m_rect;         // ボタンの矩形領域
    std::wstring m_text; // ボタンに表示する文字

    bool m_isSelected;    // 選択状態フラグ
    float m_animProgress; // アニメーション進行度（0.0f ～ 1.0f）
};