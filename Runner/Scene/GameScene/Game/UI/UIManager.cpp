#include "pch.h"
#include "UIManager.h"
#include "../Component/TutorialTextComponent.h"
#include <algorithm>
#include <cmath>
#include <WICTextureLoader.h>

namespace
{
    // テクスチャファイルパス
    const wchar_t* CTRL_UI_TEXTURE_PATH = L"Resources/Textures/Ctrl_UI.png";
}

UIManager::UIManager()
{
}

/**
 * @brief UI初期化
 *
 * @param context ゲーム全体の共有データ
 * @param stage ミニマップ生成用のステージ情報
 */
void UIManager::Initialize(GameContext& context, Stage* stage)
{
    // 各UIモジュールのインスタンス化と初期化
    m_interactUI = std::make_unique<InteractUI>();
    m_interactUI->Initialize(context);

    m_minimapUI = std::make_unique<MinimapUI>();
    m_minimapUI->Initialize(context.deviceResources.GetD3DDevice(), context.deviceResources.GetD3DDeviceContext(),
                            stage);

    m_staminaUI = std::make_unique<StaminaUI>();
    m_staminaUI->Initialize(context.deviceResources.GetD3DDevice(), context.deviceResources.GetD3DDeviceContext());

    // ★ 心電図UIの初期化
    m_heartbeatUI = std::make_unique<HeartbeatUI>();
    m_heartbeatUI->Initialize(context.deviceResources.GetD3DDevice());

    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context3D);
    m_states = std::make_unique<DirectX::CommonStates>(device);
    m_tutorialTextCache.clear();

    // 操作説明用の固定UIテクスチャを読み込み、元解像度をキャッシュする
    m_operationTexWidth = 0.0f;
    m_operationTexHeight = 0.0f;
    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    if (SUCCEEDED(DirectX::CreateWICTextureFromFile(device, context3D, CTRL_UI_TEXTURE_PATH, resource.GetAddressOf(),
                                                    m_operationUITexture.ReleaseAndGetAddressOf())))
    {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> tex2D;
        if (SUCCEEDED(resource.As(&tex2D)))
        {
            D3D11_TEXTURE2D_DESC desc;
            tex2D->GetDesc(&desc);
            m_operationTexWidth = static_cast<float>(desc.Width);
            m_operationTexHeight = static_cast<float>(desc.Height);
        }
    }
}

/**
 * @brief UIの更新
 *
 * @param context ゲーム全体の共有データ
 * @param player プレイヤー情報
 * @param enemyPositions ミニマップに表示するための敵の座標リスト
 */
void UIManager::Update(GameContext& context, const Player* player,
                       const std::vector<DirectX::SimpleMath::Vector3>& enemyPositions)
{
    if (player)
    {
        // ミニマップに必要なプレイヤーと敵の座標を渡す
        m_minimapUI->Update(player->GetPosition(), enemyPositions);

        // インタラクト可能状態とその対象座標をプレイヤーから取得
        m_canInteract = player->CanInteract();
        m_interactTargetPos = player->GetInteractTargetPos();

        // スタミナバーに反映させるためにプレイヤーの現在スタミナを取得
        m_staminaUI->Update(player->GetStaminaRatio(), player->GetIsExhausted());

        // 最も近い敵との距離を計算して心電図UIを更新する
        float closestDistSq = 1000.0f * 1000.0f;
        DirectX::SimpleMath::Vector3 playerPos = player->GetPosition();

        for (const auto& enemyPos : enemyPositions)
        {
            float distSq = DirectX::SimpleMath::Vector3::DistanceSquared(playerPos, enemyPos);
            if (distSq < closestDistSq)
            {
                closestDistSq = distSq;
            }
        }

        float dt = static_cast<float>(context.timer.GetElapsedSeconds());
        m_heartbeatUI->Update(dt, std::sqrt(closestDistSq));
    }
}

/**
 * @brief UIを描画
 *
 * @param context ゲーム全体の共有データ
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void UIManager::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    // インタラクトUI
    if (m_canInteract && m_interactUI)
    {
        m_interactUI->Render(context, m_interactTargetPos, view, proj);
    }

    // 画面左下のスタミナUI
    if (m_staminaUI)
    {
        m_staminaUI->Render(context);
    }

    // 画面右上のミニマップUI
    if (m_minimapUI)
    {
        m_minimapUI->Render(context);
    }

    // SpriteBatchを使った2D UIの描画フェーズ
    auto outputSize = context.deviceResources.GetOutputSize();
    float screenWidth = static_cast<float>(outputSize.right - outputSize.left);
    float screenHeight = static_cast<float>(outputSize.bottom - outputSize.top);

    // 心電図の描画
    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->NonPremultiplied());
    if (m_heartbeatUI)
    {
        m_heartbeatUI->Render(m_spriteBatch.get(), screenWidth, screenHeight);
    }
    m_spriteBatch->End();

    // 加算合成を使用して操作UIを画面全体に薄く重ねる
    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->Additive());

    if (m_operationUITexture)
    {
        if (m_operationTexWidth > 0.0f)
        {
            // 画面サイズに収まるようにアスペクト比を維持してスケールを計算する
            float scale = screenWidth / m_operationTexWidth;

            DirectX::SimpleMath::Vector2 pos(0.0f, 0.0f);
            DirectX::SimpleMath::Vector2 origin(0.0f, 0.0f);
            DirectX::SimpleMath::Vector2 scaleVec(scale, scale);

            m_spriteBatch->Draw(m_operationUITexture.Get(), pos, nullptr, DirectX::Colors::White, 0.0f, origin,
                                scaleVec);
        }
        else
        {
            // フォールバック
            RECT destRect;
            destRect.left = 0;
            destRect.top = 0;
            destRect.right = static_cast<LONG>(screenWidth);
            destRect.bottom = static_cast<LONG>(screenHeight);
            m_spriteBatch->Draw(m_operationUITexture.Get(), destRect, nullptr, DirectX::Colors::White);
        }
    }

    m_spriteBatch->End();
}

/**
 * @brief プレイヤーの近くにあるチュートリアルテキストを画面に描画する
 */
void UIManager::RenderTutorialTexts(GameContext& context, TextRenderer* textRenderer,
                                    const std::vector<TutorialTextComponent*>& activeTexts)
{
    if (activeTexts.empty() || !textRenderer)
        return;

    auto outputSize = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(outputSize.right - outputSize.left);
    float screenH = static_cast<float>(outputSize.bottom - outputSize.top);
    float centerX = screenW / 2.0f;
    float centerY = screenH / 2.0f;

    // テキストスケールのUIスケーリング計算
    float uiScale = std::min(screenW / 1280.0f, screenH / 720.0f);

    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->NonPremultiplied());

    const DirectX::SimpleMath::Color shadowColor(0.0f, 0.0f, 0.0f, 1.0f);
    const DirectX::SimpleMath::Color mainColor(1.0f, 1.0f, 1.0f, 1.0f);
    constexpr DirectX::SimpleMath::Vector2 shadowOffsets[] = {{-2, -2}, {2, -2}, {-2, 2}, {2, 2}};

    for (const auto* tutorialComp : activeTexts)
    {
        if (!tutorialComp)
            continue;

        // wchar_t への変換（キャッシュ利用で毎フレームのヒープ割り当てと変換を回避）
        const std::string& utf8_str = tutorialComp->GetText();
        auto cacheIt = m_tutorialTextCache.find(utf8_str);
        if (cacheIt == m_tutorialTextCache.end())
        {
            std::wstring converted;
            if (!utf8_str.empty())
            {
                int size_needed =
                    MultiByteToWideChar(CP_UTF8, 0, utf8_str.data(), static_cast<int>(utf8_str.size()), nullptr, 0);
                if (size_needed > 0)
                {
                    converted.resize(static_cast<size_t>(size_needed));
                    MultiByteToWideChar(CP_UTF8, 0, utf8_str.data(), static_cast<int>(utf8_str.size()),
                                        converted.data(), size_needed);
                }
            }
            cacheIt = m_tutorialTextCache.emplace(utf8_str, std::move(converted)).first;
        }

        const std::wstring& wText = cacheIt->second;

        // オフセット位置の計算
        DirectX::SimpleMath::Vector2 pos;
        pos.x = centerX + (tutorialComp->GetScreenOffset().x * uiScale);
        pos.y = centerY + (tutorialComp->GetScreenOffset().y * uiScale);

        const float textScale = tutorialComp->GetTextScale();

        // 文字の黒い縁取りを描画
        for (int i = 0; i < 4; ++i)
        {
            textRenderer->DrawString(m_spriteBatch.get(), wText.c_str(), pos + shadowOffsets[i], shadowColor,
                                     TextAlignment::Center, textScale);
        }

        // メインのテキストを描画
        textRenderer->DrawString(m_spriteBatch.get(), wText.c_str(), pos, mainColor, TextAlignment::Center, textScale);
    }

    m_spriteBatch->End();
}