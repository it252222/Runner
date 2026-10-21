//--------------------------------------------------------------------------------------
// File: GamesScene.cpp
//
// 新規シーン作成時の元にするファイル
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#include "pch.h"
#include "GameScene.h"


using namespace DirectX;

// 更新
void GamesScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

    m_gameManager->Update(gameContext);

    if (m_gameManager->GetReturnToTitle())
    {
        sceneController.RequestSwitch(SceneId::TitleScene);
        return;
    }

    if (m_gameManager->GetIsPlayerDead())
    {
        sceneController.RequestSwitch(SceneId::GameOverScene);
    }

    if (m_gameManager->GetIsPlayerEscaped())
    {
        m_gameManager->PrepareResultData();
        sceneController.RequestSwitch(SceneId::ResultScene);
    }

    AudioManager::GetInstance().Update();

    debugRenderer.DrawText({10.0f, 0.0f}, L"SceneA");
    debugRenderer.DrawText({10.0f, 25.0f}, L"W,A,S,D : Move Player  /  SPACE : Jump");
}

// 描画
void GamesScene::Render(GameContext& gameContext)
{
    m_gameManager->Render(gameContext);
}

// シーン切り替え時に呼び出される関数
void GamesScene::OnEnter(GameContext& gameContext)
{
    m_gameManager = std::make_unique<GameManager>();

    m_gameManager->Initialize(gameContext);

    AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/GameBGM.wav", 0.5f);
}