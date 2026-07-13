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

using namespace DirectX;

// 更新
void TitleScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    sceneController;

    m_title.Update(gameContext);

	Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

	if (m_title.IsStartClicked())
    {
        sceneController.RequestSwitch(SceneId::GamesScene);
    }

	else if (m_title.IsEditClicked())
    {
        sceneController.RequestSwitch(SceneId::StageEditorScene);
    }

    else if (m_title.IsExitClicked())
    {
        PostQuitMessage(0);
    }

	debugRenderer.DrawText({ 0.0f, 0.0f }, L"TitleScene");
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
    m_titleTextRenderer->Initialize(gameContext.deviceResources.GetD3DDevice(), L"Resources/font/Lubrifont_54.spritefont");

    m_title.Initialize(gameContext, m_textRenderer.get());
}