//--------------------------------------------------------------------------------------
// File: GameOverScene.h
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#pragma once

#include "../../ImaseLib/SceneManager.h"
#include "GameContext.h"
#include "../SceneId.h"

#include "GameOver.h"
#include "AudioManager.h"

class GameOverScene : public Imase::SceneBase<SceneId, GameContext>
{
public:
    // 更新
    void Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext) override;

    // 描画
    void Render(GameContext& gameContext) override;

    // シーン切り替え時に呼び出される関数
    void OnEnter(GameContext& gameContext) override;

private:
    GameOver m_gameOver;
};