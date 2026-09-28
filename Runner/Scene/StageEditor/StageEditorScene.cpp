//--------------------------------------------------------------------------------------
// File: StageEditorScene.cpp
//
// 新規シーン作成時の元にするファイル
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#include "pch.h"
#include "StageEditorScene.h"

#include "InputManager.h"

using namespace DirectX;

// 更新
void StageEditorScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    sceneController;

	auto& keyboardTracker = InputManager::GetInstance().GetKeyboardTracker();

	Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

	m_stageEditor->Update(gameContext);

	if (keyboardTracker.pressed.Escape)
    {
       sceneController.RequestSwitch(SceneId::TitleScene);
    }

	debugRenderer.DrawText({ 0.0f, 0.0f }, L"StageEditorScene");
}

// 描画
void StageEditorScene::Render(GameContext& gameContext)
{
	gameContext;

	m_stageEditor->Render(gameContext);
}

// シーン切り替え時に呼び出される関数
void StageEditorScene::OnEnter(GameContext& gameContext)
{
	gameContext;
    m_stageEditor = std::make_unique<StageEditor>();
    m_stageEditor->Initialize(gameContext.deviceResources.GetD3DDevice(),
                              gameContext.deviceResources.GetD3DDeviceContext());

	m_stageEditor->LoadMapData("Resources/Map/MapConfig.json", 0);
}
