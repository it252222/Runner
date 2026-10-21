#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
#include <wrl/client.h>
#include <SpriteBatch.h>
#include <memory>
#include <string>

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
    void CreateBlankTexture(ID3D11Device* device);

    bool m_isActive = false; // アクティブ状態フラグ

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture; // 白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // スプライトバッチ
    std::unique_ptr<DirectX::CommonStates> m_states;                 // コモンステート
    std::unique_ptr<TextRenderer> m_textRenderer;                    // 通常テキストレンダラー
    std::unique_ptr<TextRenderer> m_largeTextRenderer;               // 大型テキストレンダラー

    static constexpr float BG_ALPHA = 0.85f;                    // 背景のアルファ値
    static constexpr float TITLE_POS_X = 100.0f;                // タイトルX座標
    static constexpr float TITLE_POS_Y = 200.0f;                // タイトルY座標
    static constexpr float MSG_POS_Y = 320.0f;                  // サブメッセージY座標
    static constexpr int WHITE_TEXTURE_DIM = 1;                 // 白テクスチャ寸法
    static constexpr uint32_t WHITE_TEXTURE_COLOR = 0xFFFFFFFF; // 白テクスチャ色値
};