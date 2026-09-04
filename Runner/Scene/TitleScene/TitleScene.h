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
#include "../../AudioManager.h"
#include "../../SettingsUI.h"

#include <future>

// タイトル画面の処理とシーン遷移を管理するクラス
class TitleScene : public Imase::SceneBase<SceneId, GameContext>
{
public:
    // 更新処理
    void Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext) override;

    // 描画処理
    void Render(GameContext& gameContext) override;

    // シーン遷移時の初期化処理
    void OnEnter(GameContext& gameContext) override;

private:
    // --- パラメーター定数 ---
    static constexpr float BGM_VOLUME = 0.3f;
    static constexpr float CLEAR_COLOR_R = 0.02f;
    static constexpr float CLEAR_COLOR_G = 0.02f;
    static constexpr float CLEAR_COLOR_B = 0.02f;
    static constexpr float LOADING_TEXT_OFFSET_Y = 30.0f;

    Title m_title;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<TextRenderer> m_textRenderer;
    std::unique_ptr<TextRenderer> m_titleTextRenderer;

    std::future<void> m_loadTask;
    bool m_isLoading = false;

    std::unique_ptr<SettingsUI> m_settingsUI;
    bool m_isSettingsOpen = false;
};