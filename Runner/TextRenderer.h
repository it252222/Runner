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

class TextRenderer
{
public:
    TextRenderer();
    void Initialize(ID3D11Device* device, const wchar_t* fontPath);

    // 座標指定での描画 (scale引数を追加)
    void DrawString(DirectX::SpriteBatch* spriteBatch, const wchar_t* text, DirectX::SimpleMath::Vector2 position,
                    DirectX::SimpleMath::Color color = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f),
                    TextAlignment alignment = TextAlignment::Left, float scale = 1.0f);

    // %d, %f などのフォーマット指定子を利用した描画 
    void DrawFormatString(DirectX::SpriteBatch* spriteBatch, DirectX::SimpleMath::Vector2 position,
                          DirectX::SimpleMath::Color color, TextAlignment alignment, float scale, const wchar_t* format,
                          ...);

    // 矩形(RECT)を指定し、その中に合わせた描画
    void DrawStringInRect(DirectX::SpriteBatch* spriteBatch, const wchar_t* text, const RECT& rect,
                          DirectX::SimpleMath::Color color = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f),
                          TextAlignment alignment = TextAlignment::Center, float scale = 1.0f);

private:
    std::unique_ptr<DirectX::SpriteFont> m_font;
};