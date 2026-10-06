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
#include "TextRenderer.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include "../GameScene/Game/Stage/Stage.h"
#include "../GameEngine/EngineRenderState.h"

using namespace DirectX;

/**
 * @brief シーンの更新処理を行います。
 * @param sceneController シーン切り替え用コントローラー
 * @param gameContext ゲーム全体の共有データ
 */
void TitleScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    if (m_isSettingsOpen)
    {
        auto res = m_settingsUI->Update(gameContext, false);
        if (res == SettingsUI::Result::Close)
        {
            m_isSettingsOpen = false;
            m_title.ResetSettingsClicked();
        }
        return;
    }

    m_title.Update(gameContext);

    if (m_title.IsSettingsClicked())
    {
        m_isSettingsOpen = true;
        m_settingsUI->ResetState();
    }

    Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

    if (m_isLoading)
    {
        if (m_loadTask.valid() && m_loadTask.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
        {
            m_isLoading = false;
        }
    }

    if (!m_isLoading)
    {
        if (m_title.IsStartClicked())
        {
            sceneController.RequestSwitch(SceneId::GamesScene);
        }
        else if (m_title.IsEditClicked())
        {
            sceneController.RequestSwitch(SceneId::StageEditorScene);
        }
    }

    if (m_title.IsExitClicked())
    {
        PostQuitMessage(0);
    }

    AudioManager::GetInstance().Update();

    debugRenderer.DrawText({0.0f, 0.0f}, L"TitleScene");

    if (m_isLoading)
    {
        debugRenderer.DrawText({0.0f, LOADING_TEXT_OFFSET_Y}, L"Loading Level & Resources...");
    }
}

/**
 * @brief シーンの描画処理を行います。
 * @param gameContext ゲーム全体の共有データ
 */
void TitleScene::Render(GameContext& gameContext)
{
    auto context3D = gameContext.deviceResources.GetD3DDeviceContext();
    auto rtv = gameContext.deviceResources.GetRenderTargetView();
    auto dsv = gameContext.deviceResources.GetDepthStencilView();

    const float clearColor[4] = {CLEAR_COLOR_R, CLEAR_COLOR_G, CLEAR_COLOR_B, 1.0f};
    context3D->ClearRenderTargetView(rtv, clearColor);
    context3D->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);

    m_title.Render(gameContext, m_textRenderer.get(), m_titleTextRenderer.get());

    if (m_isSettingsOpen && m_settingsUI)
    {
        m_settingsUI->Draw(gameContext, m_textRenderer.get(), false);
    }
}

/**
 * @brief シーン切り替え時（開始時）に呼び出される初期化関数です。
 * @param gameContext ゲーム全体の共有データ
 */
void TitleScene::OnEnter(GameContext& gameContext)
{
    m_textRenderer = std::make_unique<TextRenderer>();
    m_titleTextRenderer = std::make_unique<TextRenderer>();

    m_textRenderer->Initialize(gameContext.deviceResources.GetD3DDevice(), L"Resources/font/Lubrifont_18.spritefont");
    m_titleTextRenderer->Initialize(gameContext.deviceResources.GetD3DDevice(),
                                    L"Resources/font/Lubrifont_54.spritefont");

    m_title.Initialize(gameContext, m_textRenderer.get());

    m_settingsUI = std::make_unique<SettingsUI>();
    m_settingsUI->Initialize(gameContext);
    m_isSettingsOpen = false;

    AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/TitleBGM.wav", BGM_VOLUME);

    auto device = gameContext.deviceResources.GetD3DDevice();
    m_isLoading = true;

    std::vector<std::string> paths = {"Resources/Stage/Floor_1.csv", "Resources/Stage/Floor_2.csv",
                                      "Resources/Stage/Floor_3.csv", "Resources/Stage/Floor_4.csv"};

    m_loadTask = std::async(std::launch::async,
                            [device, paths, &gameContext]()
                            {
                                auto& rm = ResourceManager::GetInstance();
                                DirectX::EffectFactory fx(device);
                                fx.SetDirectory(L"Resources/Models");

                                rm.GetModel(device, L"Resources/Models/Walking.sdkmesh", fx);
                                rm.GetModel(device, L"Resources/Models/Utah_Teapot.sdkmesh", fx);
                                rm.GetAnimation(L"Resources/Models/Walking.sdkmesh_anim");

                                Stage tempStage;
                                tempStage.Initialize(gameContext, paths);
                            });
}