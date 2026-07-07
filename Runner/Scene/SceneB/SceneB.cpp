//--------------------------------------------------------------------------------------
// File: SceneB.cpp
//
// 新規シーン作成時の元にするファイル
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#include "pch.h"
#include "SceneB.h"
#include <algorithm>

using namespace DirectX;
SdkmeshTest test;

// 更新
void SceneB::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    float dt = static_cast<float>(gameContext.timer.GetElapsedSeconds());

    // アニメーションの更新
    test.Update(dt);

    auto kb = DirectX::Keyboard::Get().GetState();

    // ==========================================
    // デバッグカメラの操作処理
    // ==========================================
    float moveSpeed = 5.0f * dt; // 移動速度
    float turnSpeed = 2.0f * dt; // 回転速度

    // ① 視点の回転（矢印キー）
    if (kb.Up)
        m_cameraPitch -= turnSpeed;
    if (kb.Down)
        m_cameraPitch += turnSpeed;
    if (kb.Left)
        m_cameraYaw -= turnSpeed;
    if (kb.Right)
        m_cameraYaw += turnSpeed;

    // 真上・真下を向きすぎないように角度を制限
    m_cameraPitch = std::max(-1.5f, std::min(1.5f, m_cameraPitch));

    // ② カメラの移動ベクトルを作成（WASDキー + Q/Eキー）
    DirectX::SimpleMath::Vector3 move = DirectX::SimpleMath::Vector3::Zero;
    if (kb.W)
        move.z += 1.0f; // 前
    if (kb.S)
        move.z -= 1.0f; // 後
    if (kb.A)
        move.x -= 1.0f; // 左
    if (kb.D)
        move.x += 1.0f; // 右
    if (kb.Q)
        move.y -= 1.0f; // 下
    if (kb.E)
        move.y += 1.0f; // 上

    // カメラが向いている方向に合わせて、移動方向を補正する
    DirectX::SimpleMath::Matrix rot =
        DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_cameraYaw, m_cameraPitch, 0.0f);
    move = DirectX::SimpleMath::Vector3::TransformNormal(move, rot);

    // カメラの座標を更新
    m_cameraPos += move * moveSpeed;
}

// 描画
void SceneB::Render(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    auto size = gameContext.deviceResources.GetOutputSize();

    // 引き伸ばし問題の修正：画面の幅と高さを正確に計算
    float width = static_cast<float>(size.right - size.left);
    float height = static_cast<float>(size.bottom - size.top);
    if (height == 0.0f)
        height = 1.0f; // ゼロ除算防止
    float aspectRatio = width / height;

    // ==========================================
    // 操作可能なカメラの View・Projection 行列の作成
    // ==========================================
    // カメラの向いている方向ベクトルを計算
    DirectX::SimpleMath::Matrix rot =
        DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_cameraYaw, m_cameraPitch, 0.0f);
    DirectX::SimpleMath::Vector3 forward =
        DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::Forward, rot);

    // 注視点 ＝ カメラの位置 ＋ 向いている方向
    DirectX::SimpleMath::Vector3 focus = m_cameraPos + forward;

    DirectX::XMMATRIX view = DirectX::XMMatrixLookAtLH(m_cameraPos, focus, DirectX::SimpleMath::Vector3::Up);

    DirectX::XMMATRIX proj =
        DirectX::XMMatrixPerspectiveFovLH(DirectX::XMConvertToRadians(45.0f), aspectRatio, 0.1f, 100.0f);

    test.Render(context, view, proj);
}

// シーン切り替え時に呼び出される関数
void SceneB::OnEnter(GameContext& gameContext)
{
	gameContext;
    test.Initialize(gameContext.deviceResources.GetD3DDevice(), gameContext.deviceResources.GetD3DDeviceContext());
}
