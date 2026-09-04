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
#include "../GameScene/Game/ResourceManager.h"
#include "../GameScene/Game/Stage/Stage.h"

using namespace DirectX;

// 更新
void TitleScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    sceneController;


    m_title.Update(gameContext);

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
        debugRenderer.DrawText({0.0f, 30.0f}, L"Loading Level & Resources...");
    }
}

// 描画
void TitleScene::Render(GameContext& gameContext)
{
    gameContext;
    auto context3D = gameContext.deviceResources.GetD3DDeviceContext();
    auto rtv = gameContext.deviceResources.GetRenderTargetView();
    auto dsv = gameContext.deviceResources.GetDepthStencilView();

    // タイトル画面用の背景色（黒）でクリア
    const float clearColor[4] = {0.02f, 0.02f, 0.02f, 1.0f};
    context3D->ClearRenderTargetView(rtv, clearColor);
    context3D->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);

    // メイン描画
    m_title.Render(gameContext, m_textRenderer.get(), m_titleTextRenderer.get());
}

// シーン切り替え時に呼び出される関数
void TitleScene::OnEnter(GameContext& gameContext)
{
    m_textRenderer = std::make_unique<TextRenderer>();
    m_titleTextRenderer = std::make_unique<TextRenderer>();

    m_textRenderer->Initialize(gameContext.deviceResources.GetD3DDevice(), L"Resources/font/Lubrifont_18.spritefont");
    m_titleTextRenderer->Initialize(gameContext.deviceResources.GetD3DDevice(),
                                    L"Resources/font/Lubrifont_54.spritefont");

    m_title.Initialize(gameContext, m_textRenderer.get());

    AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/TitleBGM.wav", 0.3f);

    auto device = gameContext.deviceResources.GetD3DDevice();
    m_isLoading = true;

    // ステージ生成のぱす
    std::vector<std::string> paths = {"Resources/Stage/Floor_1.csv", "Resources/Stage/Floor_2.csv",
                                      "Resources/Stage/Floor_3.csv", "Resources/Stage/Floor_4.csv"};

    m_loadTask = std::async(std::launch::async,
                            [device, paths, &gameContext]()
                            {
                                auto& rm = ResourceManager::GetInstance();
                                DirectX::EffectFactory fx(device);
                                fx.SetDirectory(L"Resources/Models");

                                // キャラクターやアイテムのモデルをロード
                                rm.GetModel(device, L"Resources/Models/Walking.sdkmesh", fx);
                                rm.GetModel(device, L"Resources/Models/Utah_Teapot.sdkmesh", fx);
                                rm.GetAnimation(L"Resources/Models/Walking.sdkmesh_anim");

                                // ステージデータの構築をプレロード
                                Stage tempStage;
                                tempStage.Initialize(gameContext, paths);
                            });
}