#include "pch.h"
#include "GameOver.h"

/**
 * @brief 初期化処理
 *
 * @param context ゲームコンテキスト
 */
void GameOver::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context3D);
    m_states = std::make_unique<DirectX::CommonStates>(device);

    CreateBlankTexture(device);

    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(device, L"Resources/font/Lubrifont_18.spritefont");

    m_largeTextRenderer = std::make_unique<TextRenderer>();
    m_largeTextRenderer->Initialize(device, L"Resources/font/Lubrifont_54.spritefont");
}

/**
 * @brief ゲームオーバー画面を表示状態にする
 */
void GameOver::Show()
{
    m_isActive = true;
}

/**
 * @brief 更新処理
 *
 * @param context ゲームコンテキスト
 */
void GameOver::Update(GameContext& context)
{
    if (!m_isActive)
        return;

    // 変数要素がないため、特に毎フレームの数値計算などは不要
    context;
}

/**
 * @brief 描画処理
 *
 * @param context ゲームコンテキスト
 */
void GameOver::Render(GameContext& context)
{
    if (!m_isActive)
        return;

    auto outputSize = context.deviceResources.GetOutputSize();
    int screenW = outputSize.right - outputSize.left;
    int screenH = outputSize.bottom - outputSize.top;

    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->NonPremultiplied());

    // 背景を半透明の黒で覆う
    DirectX::SimpleMath::Vector2 bgPos(0, 0);
    DirectX::SimpleMath::Vector2 bgScale(static_cast<float>(screenW), static_cast<float>(screenH));
    DirectX::SimpleMath::Color bgColor(0.05f, 0.0f, 0.0f, BG_ALPHA);
    m_spriteBatch->Draw(m_blankTexture.Get(), bgPos, nullptr, bgColor, 0.0f, DirectX::SimpleMath::Vector2::Zero, bgScale);

    // ゲームオーバーの大きなタイトルテキスト
    if (m_largeTextRenderer)
    {
        m_largeTextRenderer->DrawString(m_spriteBatch.get(), L"GAME OVER", DirectX::SimpleMath::Vector2(TITLE_POS_X, TITLE_POS_Y),
                                        DirectX::SimpleMath::Color(0.9f, 0.1f, 0.1f, 1.0f), TextAlignment::Left, 1.0f);
    }

    // 捕まった際のメッセージや操作案内
    if (m_textRenderer)
    {
        m_textRenderer->DrawString(m_spriteBatch.get(), L"あなたは捕まってしまった", DirectX::SimpleMath::Vector2(TITLE_POS_X, MSG_POS_Y),
                                   DirectX::SimpleMath::Color(0.7f, 0.7f, 0.7f, 1.0f), TextAlignment::Left);
    
        m_textRenderer->DrawString(m_spriteBatch.get(), L"SPACEを押してタイトルに戻る", DirectX::SimpleMath::Vector2(TITLE_POS_X, MSG_POS_Y + 200), 
            DirectX::SimpleMath::Color(0.7f, 0.7f, 0.7f, 1.0f), TextAlignment::Left);
    }

    m_spriteBatch->End();
}

/**
 * @brief 描画用の白テクスチャを作成する
 *
 * @param device Direct3Dデバイス
 */
void GameOver::CreateBlankTexture(ID3D11Device* device)
{
    uint32_t pixel = WHITE_TEXTURE_COLOR;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = WHITE_TEXTURE_DIM;
    desc.Height = WHITE_TEXTURE_DIM;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA initData = {&pixel, sizeof(uint32_t), 0};
    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
    device->CreateTexture2D(&desc, &initData, tex.GetAddressOf());
    device->CreateShaderResourceView(tex.Get(), nullptr, m_blankTexture.ReleaseAndGetAddressOf());
}