#include "pch.h"
#include "TutorialScene.h"

using namespace DirectX;

// シーン切り替え時に呼び出される関数
void TutorialScene::OnEnter(GameContext& gameContext)
{
    // GameManagerを初期化
    m_gameManager = std::make_unique<GameManager>();
    m_gameManager->Initialize(gameContext, "Resources/Map/TutorialMap.json", true);
}

// 更新
void TutorialScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    if (m_gameManager)
    {
        m_gameManager->Update(gameContext);

        // プレイヤーが敵に捕まったり脱出したらタイトルシーンに遷移
        if (m_gameManager->GetIsPlayerEscaped())
        {
            sceneController.RequestSwitch(SceneId::TitleScene);
        }
        // プレイヤーが死亡した場合はチュートリアルシーンを再読み込み
        if (m_gameManager->GetIsPlayerDead())
        {
            sceneController.RequestSwitch(SceneId::TutorialScene);
        }

    }
}

// 描画
void TutorialScene::Render(GameContext& gameContext)
{
    if (m_gameManager)
    {
        m_gameManager->Render(gameContext);
    }
}