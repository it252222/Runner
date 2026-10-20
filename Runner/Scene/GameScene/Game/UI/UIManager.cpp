#include "pch.h"
#include "UIManager.h"
#include <WICTextureLoader.h>

using namespace DirectX;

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

    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context3D);
    m_states = std::make_unique<DirectX::CommonStates>(device);

    // 操作説明用の固定UIテクスチャを読み込む
    DirectX::CreateWICTextureFromFile(device, context3D, CTRL_UI_TEXTURE_PATH, nullptr,
                                      m_operationUITexture.ReleaseAndGetAddressOf());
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

    // 加算合成を使用して画面全体に薄く重ねる
    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->Additive());

    if (m_operationUITexture)
    {
        auto outputSize = context.deviceResources.GetOutputSize();
        RECT destRect;
        destRect.left = 0;
        destRect.top = 0;
        destRect.right = outputSize.right - outputSize.left;  // 画面の幅に合わせて引き伸ばす
        destRect.bottom = outputSize.bottom - outputSize.top; // 画面の高さに合わせて引き伸ばす

        m_spriteBatch->Draw(m_operationUITexture.Get(), destRect, nullptr, DirectX::Colors::White);
    }

    m_spriteBatch->End();
}