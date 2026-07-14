#include "pch.h"
#include "UIManager.h"
#include <WICTextureLoader.h>

using namespace DirectX;

/**
 * @brief UIManagerのコンストラクタ
 */
UIManager::UIManager()
{
}

/**
 * @brief ミニマップやスタミナバーなど、すべてのUIコンポーネントを初期化します。
 * @param context ゲーム全体の共有データ
 * @param stage ミニマップ生成用のステージ情報
 */
void UIManager::Initialize(GameContext& context, Stage* stage)
{
    m_interactUI = std::make_unique<InteractUI>();
    m_interactUI->Initialize(context);

    m_minimapUI = std::make_unique<MinimapUI>();
    m_minimapUI->Initialize(context.deviceResources.GetD3DDevice(), context.deviceResources.GetD3DDeviceContext(),
                            stage);

    m_staminaUI = std::make_unique<StaminaUI>();
    m_staminaUI->Initialize(context.deviceResources.GetD3DDevice(), context.deviceResources.GetD3DDeviceContext());

    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context3D);
    m_states = std::make_unique<DirectX::CommonStates>(device);

    int ctrl = DirectX::CreateWICTextureFromFile(device, context3D, L"Resources/Textures/Ctrl_UI.png", nullptr,
                                                   m_operationUITexture.ReleaseAndGetAddressOf());

}

/**
 * @brief プレイヤーのステータスや敵の位置を読み取り、各UIの表示状態を更新します。
 * @param context ゲーム全体の共有データ
 * @param player プレイヤー情報（スタミナやインタラクト状態の取得用）
 * @param enemyPositions ミニマップに表示するための敵の座標リスト
 */
void UIManager::Update(GameContext& context, const Player* player,
                       const std::vector<DirectX::SimpleMath::Vector3>& enemyPositions)
{
    if (player)
    {
        m_minimapUI->Update(player->GetPosition(), enemyPositions);

        m_canInteract = player->CanInteract();
        m_interactTargetPos = player->GetInteractTargetPos();

        m_staminaUI->Update(player->GetStaminaRatio(), player->GetIsExhausted());
    }
}

/**
 * @brief 画面の手前にすべてのUIコンポーネントを描画します。
 * @param context ゲーム全体の共有データ
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void UIManager::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    if (m_canInteract && m_interactUI)
    {
        m_interactUI->Render(context, m_interactTargetPos, view, proj);
    }

    if (m_staminaUI)
    {
        m_staminaUI->Render(context);
    }

    if (m_minimapUI)
    {
        m_minimapUI->Render(context);
    }

    // 操作UIの描画
    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->Additive());

    if (m_operationUITexture)
    {
        auto outputSize = context.deviceResources.GetOutputSize();
        RECT destRect;
        destRect.left = 0;
        destRect.top = 0;
        destRect.right = outputSize.right - outputSize.left;  // 画面の幅
        destRect.bottom = outputSize.bottom - outputSize.top; // 画面の高さ

        m_spriteBatch->Draw(m_operationUITexture.Get(), destRect, nullptr, DirectX::Colors::White);
    }

    m_spriteBatch->End();
}