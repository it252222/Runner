#pragma once
#include "GameContext.h"
#include "Button.h"
#include "TextRenderer.h"
#include <vector>
#include <memory>

class Title
{
public:
    void Initialize(GameContext& context, TextRenderer* textRenderer);
    void Update(GameContext& context);
    void Render(GameContext& context, TextRenderer* textRenderer);

    bool IsStartClicked() const;
    bool IsEditClicked() const;
    bool IsExitClicked() const;

private:
    void CreateBlankTexture(ID3D11Device* device);

    std::vector<Button> m_buttons;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<DirectX::CommonStates> m_states;
};