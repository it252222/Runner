//--------------------------------------------------------------------------------------
// File: SceneA.cpp
//
// 新規シーン作成時の元にするファイル
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#include "pch.h"
#include "SceneA.h"

using namespace DirectX;

void SceneA::OnEnter(GameContext& gameContext)
{
    m_stage = std::make_unique<Stage>();
    m_stage->Initialize(gameContext); // ★ Stageの初期化を呼ぶ

    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);

    m_floor = std::make_unique<Floor>();
    m_floor->Initialize(gameContext.deviceResources.GetD3DDevice(), gameContext.deviceResources.GetD3DDeviceContext());

    m_cameraPos = DirectX::XMFLOAT3(0.0f, 0.0f, -6.0f); // 全体が見えるように少し後ろへ下げる
}

void SceneA::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
	Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

	// スペースキーが押されたら
	if (gameContext.keyboardTracker.pressed.Space)
	{
        // シーンBへ切り替え
        sceneController.RequestSwitch(SceneId::SceneB);
	}

	debugRenderer.DrawText({ 0.0f, 0.0f }, L"SceneA");
}

// 描画
void SceneA::Render(GameContext& gameContext)
{
	gameContext;
}

// シーン切り替え時に呼び出される関数
void SceneA::OnEnter(GameContext& gameContext)
{
	gameContext;
}
