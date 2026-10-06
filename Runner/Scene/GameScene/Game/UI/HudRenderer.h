// Scene/GameScene/Game/UI/HudRenderer.h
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