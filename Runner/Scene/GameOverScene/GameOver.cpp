#include "pch.h"
#include "GameOver.h"
#include "../GameEngine/Engine/System/ResourceManager.h"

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
    m_blankTexture = ResourceManager::GetInstance().GetWhiteTexture(device);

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
void GameOver::Update(GameContext& /*context*/)
{
    if (!m_isActive)
        return;

    // 変数要素がないため、特に毎フレームの数値計算などは不要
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

    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, context.commonStates.NonPremultiplied());

    // 背景を半透明の黒で覆う
    DirectX::SimpleMath::Vector2 bgPos(0, 0);
    DirectX::SimpleMath::Vector2 bgScale(static_cast<float>(screenW), static_cast<float>(screenH));
    DirectX::SimpleMath::Color bgColor(0.05f, 0.0f, 0.0f, BG_ALPHA);
    m_spriteBatch->Draw(m_blankTexture.Get(), bgPos, nullptr, bgColor, 0.0f, DirectX::SimpleMath::Vector2::Zero,
                        bgScale);

    // ゲームオーバーの大きなタイトルテキスト
    if (m_largeTextRenderer)
    {
        m_largeTextRenderer->DrawString(m_spriteBatch.get(), L"GAME OVER",
                                        DirectX::SimpleMath::Vector2(TITLE_POS_X, TITLE_POS_Y),
                                        DirectX::SimpleMath::Color(0.9f, 0.1f, 0.1f, 1.0f), TextAlignment::Left, 1.0f);
    }

    // 捕まった際のメッセージや操作案内
    if (m_textRenderer)
    {
        m_textRenderer->DrawString(m_spriteBatch.get(), L"あなたは捕まってしまった",
                                   DirectX::SimpleMath::Vector2(TITLE_POS_X, MSG_POS_Y),
                                   DirectX::SimpleMath::Color(0.7f, 0.7f, 0.7f, 1.0f), TextAlignment::Left);

        m_textRenderer->DrawString(m_spriteBatch.get(), L"SPACEを押してタイトルに戻る",
                                   DirectX::SimpleMath::Vector2(TITLE_POS_X, MSG_POS_Y + 200),
                                   DirectX::SimpleMath::Color(0.7f, 0.7f, 0.7f, 1.0f), TextAlignment::Left);
    }

    m_spriteBatch->End();
}