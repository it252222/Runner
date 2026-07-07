//--------------------------------------------------------------------------------------
// File: BaseScene.h
//
// 新規シーン作成時の元にするファイル
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#pragma once

#include "../../ImaseLib/SceneManager.h"
#include "GameContext.h"
#include "../SceneId.h"

	#include <SimpleMath.h> // もし無ければ上部に追加してください
#include "SdkmeshTest.h"

class SceneB : public Imase::SceneBase<SceneId, GameContext>
{
public:

	// 更新
	void Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext) override;

	// 描画
	void Render(GameContext& gameContext) override;

	// シーン切り替え時に呼び出される関数
	void OnEnter(GameContext& gameContext) override;



    // （SceneBクラスの中に以下を追加）
private:
    DirectX::SimpleMath::Vector3 m_cameraPos = {0.0f, 1.0f, -3.0f};
    float m_cameraYaw = 0.0f;
    float m_cameraPitch = 0.0f;

};

