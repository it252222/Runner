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
// ※ 描画時に渡す scale は「基準解像度(REFERENCE_WIDTH x REFERENCE_HEIGHT)で見たときの大きさ」として扱い、
//    実際の画面サイズに応じた倍率を内部で掛けて描画する
class TextRenderer
{
public:
    TextRenderer();

    // 初期化処理
    void Initialize(ID3D11Device* device, const wchar_t* fontPath);

    // 画面サイズの設定（文字の拡大率を更新する。全インスタンス共通）
    static void SetScreenSize(float width, float height);

    // 現在の文字の拡大率を取得
    static float GetUiScale();

    // 座標指定での描画
    void DrawString(DirectX::SpriteBatch* spriteBatch, const wchar_t* text, DirectX::SimpleMath::Vector2 position,
                    DirectX::SimpleMath::Color color = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f),
                    TextAlignment alignment = TextAlignment::Left, float scale = 1.0f);

    // 座標指定での描画(std::string)
    void DrawString(DirectX::SpriteBatch* spriteBatch, const std::string& utf8Text, DirectX::SimpleMath::Vector2 position,
                    DirectX::SimpleMath::Color color = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f),
                    TextAlignment alignment = TextAlignment::Left, float scale = 1.0f);

    // フォーマット指定子を利用した描画
    void DrawFormatString(DirectX::SpriteBatch* spriteBatch, DirectX::SimpleMath::Vector2 position,
                          DirectX::SimpleMath::Color color, TextAlignment alignment, float scale, const wchar_t* format, ...);

    // 矩形を指定し描画
    void DrawStringInRect(DirectX::SpriteBatch* spriteBatch, const wchar_t* text, const RECT& rect,
                          DirectX::SimpleMath::Color color = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f),
                          TextAlignment alignment = TextAlignment::Center, float scale = 1.0f);

private:
    std::unique_ptr<DirectX::SpriteFont> m_font; // スプライトフォント

    static float s_uiScale; // 画面サイズに応じた文字の拡大率

    // --- マジックナンバー定数化 ---
    static constexpr wchar_t FONT_DEFAULT_CHAR = L'?'; // 代替文字
    static constexpr size_t TEXT_BUFFER_SIZE = 512;    // フォーマット用バッファサイズ
    static constexpr float RECT_PADDING_X = 10.0f;     // 矩形描画時の左右パディング

    // --- 画面サイズ連動 ---
    static constexpr float REFERENCE_WIDTH = 1280.0f; // 文字サイズを設計した基準解像度（幅）
    static constexpr float REFERENCE_HEIGHT = 720.0f; // 文字サイズを設計した基準解像度（高さ）
    static constexpr float MIN_UI_SCALE = 0.1f;       // 拡大率の下限（極端に小さい画面で文字が消えないようにする）
};