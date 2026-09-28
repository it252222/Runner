//--------------------------------------------------------------------------------------
// File: ResuluScene.cpp
//
// 新規シーン作成時の元にするファイル
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#include "pch.h"
#include "ResulutScene.h"
#include "InputManager.h"

using namespace DirectX;

// 更新
void ResulutScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    auto& keyboardTracker = InputManager::GetInstance().GetKeyboardTracker();

    sceneController;

	Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

	if (keyboardTracker.IsKeyPressed(DirectX::Keyboard::Space))
	{
        sceneController.RequestSwitch(SceneId::TitleScene);
	}

	debugRenderer.DrawText({600.0f, 400.0f}, L"Press SPACE to Title");

	m_result.Update(gameContext);

    AudioManager::GetInstance().Update();


	debugRenderer.DrawText({ 0.0f, 0.0f }, L"ResulutScene");
}

// 描画
void ResulutScene::Render(GameContext& gameContext)
{
	gameContext;

	m_result.Render(gameContext);
}

// シーン切り替え時に呼び出される関数
void ResulutScene::OnEnter(GameContext& gameContext)
{
	gameContext;

    AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/ResultBGM.wav", 0.3f);

	m_result.Initialize(gameContext);
    m_result.Show(GameManager::s_carriedItems);
}
