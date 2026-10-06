#pragma once
#include <memory>
#include <wrl/client.h>
#include <d3d11.h>
#include <SpriteBatch.h>
#include <SimpleMath.h>
#include "TextRenderer.h"

struct GameContext;

// HUD描画に必要な基盤を保持しよく使う描画パターンを提供するクラス。
class HudRenderer
{
public:
    void Initialize(GameContext& context);

    void BeginFrame(GameContext& context);
    void EndFrame();

    void DrawPopupText(const std::wstring& text, const RECT& rect, const DirectX::SimpleMath::Color& color,
                       TextAlignment alignment, float scale);
    void DrawFadeOverlay(GameContext& context, float alpha);

    TextRenderer* GetTextRenderer() const
    {
        return m_textRenderer.get();
    }
    DirectX::SpriteBatch* GetSpriteBatch() const
    {
        return m_spriteBatch.get();
    }

private:
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<TextRenderer> m_textRenderer;
};