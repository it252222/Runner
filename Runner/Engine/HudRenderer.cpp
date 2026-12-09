#include "pch.h"
#include "HudRenderer.h"
#include "GameContext.h"
#include "../GameEngine/Engine/System/ResourceManager.h"

void HudRenderer::Initialize(GameContext& context)
{
    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context.deviceResources.GetD3DDeviceContext());

    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(context.deviceResources.GetD3DDevice(), L"Resources/font/Lubrifont_18.spritefont");

    m_whiteTexture = ResourceManager::GetInstance().GetWhiteTexture(context.deviceResources.GetD3DDevice());
}

void HudRenderer::BeginFrame(GameContext& context)
{
    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, context.commonStates.NonPremultiplied());
}

void HudRenderer::EndFrame()
{
    m_spriteBatch->End();
}

void HudRenderer::DrawPopupText(const std::wstring& text, const RECT& rect, const DirectX::SimpleMath::Color& color,
                                TextAlignment alignment, float scale)
{
    m_textRenderer->DrawStringInRect(m_spriteBatch.get(), text.c_str(), rect, color, alignment, scale);
}

void HudRenderer::DrawFadeOverlay(GameContext& context, float alpha)
{
    if (alpha <= 0.0f)
        return;

    auto outSize = context.deviceResources.GetOutputSize();
    RECT rect = {0, 0, outSize.right - outSize.left, outSize.bottom - outSize.top};
    m_spriteBatch->Draw(m_whiteTexture.Get(), rect, DirectX::SimpleMath::Color(0.f, 0.f, 0.f, alpha));
}