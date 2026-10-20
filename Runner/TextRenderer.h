#pragma once
#include "GameContext.h"
#include <SimpleMath.h>
#include <SpriteFont.h>
#include <SpriteBatch.h>
#include <string>
#include <memory>

// 文字の配置パターン
enum class TextAlignment
{
    Left,
    Center,
    Right
};

// フォントを用いた文字列描画を管理するクラス
class TextRenderer
{
public:
    TextRenderer();

    // 初期化処理
    void Initialize(ID3D11Device* device, const wchar_t* fontPath);

    // 座標指定での描画
    void DrawString(DirectX::SpriteBatch* spriteBatch, const wchar_t* text, DirectX::SimpleMath::Vector2 position,
                    DirectX::SimpleMath::Color color = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f),
                    TextAlignment alignment = TextAlignment::Left, float scale = 1.0f);

    // フォーマット指定子を利用した描画
    void DrawFormatString(DirectX::SpriteBatch* spriteBatch, DirectX::SimpleMath::Vector2 position,
                          DirectX::SimpleMath::Color color, TextAlignment alignment, float scale, const wchar_t* format,
                          ...);

    // 矩形を指定し描画
    void DrawStringInRect(DirectX::SpriteBatch* spriteBatch, const wchar_t* text, const RECT& rect,
                          DirectX::SimpleMath::Color color = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f),
                          TextAlignment alignment = TextAlignment::Center, float scale = 1.0f);

private:
    std::unique_ptr<DirectX::SpriteFont> m_font; // スプライトフォント

    // --- マジックナンバー定数化 ---
    static constexpr wchar_t FONT_DEFAULT_CHAR = L'?'; // 代替文字
    static constexpr size_t TEXT_BUFFER_SIZE = 256;    // フォーマット用バッファサイズ
    static constexpr float RECT_PADDING_X = 10.0f;     // 矩形描画時の左右パディング
};