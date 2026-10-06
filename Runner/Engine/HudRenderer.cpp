#include "pch.h"
#include "HudRenderer.h"
#include "GameContext.h"

void HudRenderer::Initialize(GameContext& context)
{
    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context.deviceResources.GetD3DDeviceContext());

    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(context.deviceResources.GetD3DDevice(), L"Resources/font/Lubrifont_18.spritefont");

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = 1;
    desc.Height = 1;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    uint32_t color = 0xFFFFFFFF;
    D3D11_SUBRESOURCE_DATA initData = {&color, sizeof(uint32_t), 0};

    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    context.deviceResources.GetD3DDevice()->CreateTexture2D(&desc, &initData, texture.GetAddressOf());
    context.deviceResources.GetD3DDevice()->CreateShaderResourceView(texture.Get(), nullptr,
                                                                     m_whiteTexture.GetAddressOf());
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
    auto outSize = context.deviceResources.GetOutputSize();
    RECT rect = {0, 0, outSize.right - outSize.left, outSize.bottom - outSize.top};
    m_spriteBatch->Draw(m_whiteTexture.Get(), rect, DirectX::SimpleMath::Color(0.f, 0.f, 0.f, alpha));
}