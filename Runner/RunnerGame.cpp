//
// RunnerGame.cpp
//

#include "pch.h"
#include "RunnerGame.h"

#include "Scene/BaseScene/BaseScene.h"
#include "Scene/TitleScene/TitleScene.h"
#include "Scene/GameScene/GameScene.h"
#include "Scene/ResultScene/ResulutScene.h"
#include "Scene/StageEditor/StageEditorScene.h"
#include "Scene/SceneB/SceneB.h"

using namespace DirectX;
using Microsoft::WRL::ComPtr;

RunnerGame::RunnerGame() noexcept(false) : m_keyboardTracker{}, m_mouseButtonTracker{}, m_states{}, m_debugRenderer{}
{
}

/*
 * @brief エンジンからリソースを受け取って初期化する
 * 
 * @param deviceResources デバイスリソース
 * @param timer タイマー
 * 
 * @return なし
 */
void RunnerGame::Initialize(DX::DeviceResources* deviceResources, DX::StepTimer* timer)
{
    // エンジンからリソースを受け取る
    m_deviceResources = deviceResources;
    m_timer = timer;

    CreateDeviceDependentResources();
    CreateWindowSizeDependentResources();

    // TODO: Change the timer settings if you want something other than the default variable timestep mode.
    // e.g. for 60 FPS fixed timestep update logic, call:
    /*
    m_timer->SetFixedTimeStep(true);
    m_timer->SetTargetElapsedSeconds(1.0 / 60);
    */

    // シーンの登録
    m_sceneManager.RegisterScene<BaseScene>(SceneId::BaseScene);
    m_sceneManager.RegisterScene<TitleScene>(SceneId::TitleScene);
    m_sceneManager.RegisterScene<GamesScene>(SceneId::GamesScene);
    m_sceneManager.RegisterScene<ResulutScene>(SceneId::ResultScene);
    m_sceneManager.RegisterScene<StageEditorScene>(SceneId::StageEditorScene);
    m_sceneManager.RegisterScene<SceneB>(SceneId::SceneB);

    // ゲームコンテキストの設定
    m_gameContext.emplace(*m_timer, *m_deviceResources, m_keyboardTracker, m_mouseButtonTracker, *m_states,
                          *m_debugRenderer);

    // 起動シーンの設定
    m_sceneManager.SetFirstScene(SceneId::TitleScene, *m_gameContext);
}

#pragma region Frame Update

/*
 * @brief ゲームの更新処理
 * 
 * @return なし
 */
void RunnerGame::Update()
{
    float elapsedTime = float(m_timer->GetElapsedSeconds());

    // TODO: Add your game logic here.
    elapsedTime;

    // キーボードトラッカーの更新
    auto keyboard = Keyboard::Get().GetState();
    m_keyboardTracker.Update(keyboard);

    // マウスボタントラッカーの更新
    auto mouse = Mouse::Get().GetState();
    m_mouseButtonTracker.Update(mouse);

    // シーンマネージャーの更新
    m_sceneManager.Update(*m_gameContext);
}
#pragma endregion

#pragma region Frame Render
/*
 * @brief ゲームの描画処理
 * 
 * @return なし
 */
void RunnerGame::Render()
{
    // Don't try to render anything before the first Update.
    if (m_timer->GetFrameCount() == 0)
    {
        return;
    }

    // (※Clear()はエンジン側で呼ぶため削除)

    m_deviceResources->PIXBeginEvent(L"Render");
    auto context = m_deviceResources->GetD3DDeviceContext();

    // TODO: Add your rendering code here.
    context;

    // シーンマネージャーの描画
    m_sceneManager.Render(*m_gameContext);

    // デバッグ関連の文字列などを描画
    m_debugRenderer->Render(context, m_states.get());

    m_deviceResources->PIXEndEvent();

    // Show the new frame.
    // (※Present()はエンジン側で呼ぶため削除)
}
#pragma endregion

#pragma region Direct3D Resources
/*
 * @brief Direct3Dリソースの作成
 * 
 * @return なし
 */
void RunnerGame::CreateDeviceDependentResources()
{
    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();

    // TODO: Initialize device dependent objects here (independent of window size).

    // デバッグ用の描画セットの作成
    m_debugRenderer = std::make_unique<Imase::DebugRenderer>(device, context, L"Resources/Font/SegoeUI_18.spritefont");

    // コモンステートの作成
    m_states = std::make_unique<CommonStates>(device);
}

/*
 * @brief ウィンドウサイズに依存するリソースの作成
 * 
 * @return なし
 */
void RunnerGame::CreateWindowSizeDependentResources()
{
    // TODO: Initialize windows-size dependent objects here.
    if (!m_gameContext)
    {
        return;
    }
    m_sceneManager.OnWindowSizeChanged(*m_gameContext);
}

/*
 * @brief デバイスが失われた際の処理
 * 
 * @return なし
 */
void RunnerGame::OnDeviceLost()
{
    // TODO: Add Direct3D resource cleanup here.
    if (m_gameContext)
    {
        m_sceneManager.OnDeviceLost(*m_gameContext);
    }

    m_debugRenderer.reset();
    m_states.reset();
}

/*
 * @brief デバイスが復元された際の処理
 *
 * @return なし
 */
void RunnerGame::OnDeviceRestored()
{
    CreateDeviceDependentResources();
    CreateWindowSizeDependentResources();

    if (m_gameContext)
    {
        m_sceneManager.OnDeviceRestored(*m_gameContext);
    }
}

/*
 * @brief ウィンドウサイズが変更された際の処理
 *
 * @param width 新しいウィンドウ幅
 * @param height 新しいウィンドウ高さ
 *
 * @return なし
 */
void RunnerGame::OnWindowSizeChanged(int width, int height)
{
    // TODO: Game window is being resized.
    CreateWindowSizeDependentResources();
}
#pragma endregion