//--------------------------------------------------------------------------------------
// File: GameOverScene.cpp
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#include "pch.h"
#include "GameOverScene.h"
#include "InputManager.h"

using namespace DirectX;

// 更新
void GameOverScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    auto& keyboardTracker = InputManager::GetInstance().GetKeyboardTracker();

    Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

    // スペースキーでタイトルへ戻る
    if (keyboardTracker.IsKeyPressed(DirectX::Keyboard::Space))
    {
        sceneController.RequestSwitch(SceneId::TitleScene);
    }

    m_gameOver.Update(gameContext);

    AudioManager::GetInstance().Update();

    debugRenderer.DrawText({0.0f, 0.0f}, L"GameOverScene");
}

// 描画
void GameOverScene::Render(GameContext& gameContext)
{
    m_gameOver.Render(gameContext);
}

// シーン切り替え時に呼び出される関数
void GameOverScene::OnEnter(GameContext& gameContext)
{
    // 必要に応じてゲームオーバー用のBGMを再生
    AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/GameOverBGM.wav", 0.3f);

    m_gameOver.Initialize(gameContext);
    m_gameOver.Show();
}