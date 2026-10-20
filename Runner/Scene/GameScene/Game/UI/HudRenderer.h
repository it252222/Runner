#pragma once
#include "GameContext.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <memory>
#include <SpriteBatch.h>

class TextRenderer;

// HUD全体の描画を管理するクラス
class HudRenderer
{
public:
    void Initialize(GameContext& context);
    void Render(GameContext& context, bool showHitboxes);

private:
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<TextRenderer> m_textRenderer;
};