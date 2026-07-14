//--------------------------------------------------------------------------------------
// File: TitleScene.h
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

#include "TextRenderer.h"
#include "Title.h"
#include "AudioManager.h"
#include "TextRenderer.h"

#include <future>

class TitleScene : public Imase::SceneBase<SceneId, GameContext>
{
public:
    // 更新
    void Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext) override;

    // 描画
    void Render(GameContext& gameContext) override;

    // シーン切り替え時に呼び出される関数
    void OnEnter(GameContext& gameContext) override;

private:
    Title m_title;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch; // スプライトバッチ
    std::unique_ptr<TextRenderer> m_textRenderer;
    std::unique_ptr<TextRenderer> m_titleTextRenderer;

    std::future<void> m_loadTask;
    bool m_isLoading = false;
};