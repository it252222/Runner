//--------------------------------------------------------------------------------------
// File: TitleScene.cpp
//
// 新規シーン作成時の元にするファイル
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#include "pch.h"
#include "TitleScene.h"

using namespace DirectX;

// 更新
void TitleScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    sceneController;

	Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

	if (gameContext.keyboardTracker.IsKeyPressed(DirectX::Keyboard::Space))
    {
        sceneController.RequestSwitch(SceneId::GamesScene);
    }

	if (gameContext.keyboardTracker.IsKeyPressed(DirectX::Keyboard::M))
    {
        sceneController.RequestSwitch(SceneId::StageEditorScene);
    }

	debugRenderer.DrawText({ 600.0f, 400.0f }, L"Press SPACE");
	
	debugRenderer.DrawText({ 0.0f, 0.0f }, L"TitleScene");
}

// 描画
void TitleScene::Render(GameContext& gameContext)
{
	gameContext;
}

// シーン切り替え時に呼び出される関数
void TitleScene::OnEnter(GameContext& gameContext)
{
	gameContext;
}
