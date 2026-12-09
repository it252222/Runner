#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
#include <wrl/client.h>
#include <SpriteBatch.h>
#include <memory>

// ゲームオーバー画面を管理するクラス
class GameOver
{
public:
    void Initialize(GameContext& context);
    void Update(GameContext& context);
    void Render(GameContext& context);

    void Show();

    bool IsActive() const
    {
        return m_isActive;
    }

private:
    bool m_isActive = false; // アクティブ状態フラグ

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture; // 白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // スプライトバッチ
    std::unique_ptr<TextRenderer> m_textRenderer;                    // 通常テキストレンダラー
    std::unique_ptr<TextRenderer> m_largeTextRenderer;               // 大型テキストレンダラー

    static constexpr float BG_ALPHA = 0.85f;     // 背景のアルファ値
    static constexpr float TITLE_POS_X = 100.0f; // タイトルX座標
    static constexpr float TITLE_POS_Y = 200.0f; // タイトルY座標
    static constexpr float MSG_POS_Y = 320.0f;   // サブメッセージY座標
};