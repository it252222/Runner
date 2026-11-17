#pragma once

#include "../../ImaseLib/SceneManager.h"
#include "GameContext.h"
#include "../SceneId.h"
#include "../GameScene/Game/GameManager.h"
#include <memory>

class TutorialScene : public Imase::SceneBase<SceneId, GameContext>
{
public:
    // 更新
    void Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext) override;
    // 描画
    void Render(GameContext& gameContext) override;
    // シーン切り替え時に呼び出される関数
    void OnEnter(GameContext& gameContext) override;

private:
    std::unique_ptr<GameManager> m_gameManager; // ゲームマネージャーのインスタンス
};