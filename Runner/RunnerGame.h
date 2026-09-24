//
// RunnerGame.h
//

#pragma once

#include "DeviceResources.h"
#include "StepTimer.h"

#include <memory>
#include <optional>

#include "ImaseLib/DebugRenderer.h"

#include "ImaseLib/SceneManager.h"
#include "GameContext.h"
#include "Scene/SceneId.h"

#include <Keyboard.h>
#include <Mouse.h>
#include <CommonStates.h>

// ゲームのメインクラス
class RunnerGame
{
public:
    RunnerGame() noexcept(false);
    ~RunnerGame() = default;

    RunnerGame(RunnerGame&&) = default;
    RunnerGame& operator=(RunnerGame&&) = default;

    RunnerGame(RunnerGame const&) = delete;
    RunnerGame& operator=(RunnerGame const&) = delete;

    // エンジンのリソースを受け取って初期化する
    void Initialize(DX::DeviceResources* deviceResources, DX::StepTimer* timer);

    // ゲームの更新と描画処理
    void Update();
    void Render();

    // 　デバイスの状態変化に応じた処理
    void OnDeviceLost();
    void OnDeviceRestored();

    // 画面サイズの変更処理
    void OnWindowSizeChanged(int width, int height);

private:
    void CreateDeviceDependentResources();
    void CreateWindowSizeDependentResources();

    // Device resources
    DX::DeviceResources* m_deviceResources = nullptr;

    // Rendering loop timer
    DX::StepTimer* m_timer = nullptr;

    // --------------------------------------------------------------------- //

private:
    // キーボードトラッカー
    DirectX::Keyboard::KeyboardStateTracker m_keyboardTracker;

    // マウスボタントラッカー
    DirectX::Mouse::ButtonStateTracker m_mouseButtonTracker;

    // コモンステート
    std::unique_ptr<DirectX::CommonStates> m_states;

    // デバッグ用の描画セット
    std::unique_ptr<Imase::DebugRenderer> m_debugRenderer;

    // ゲームコンテキスト
    std::optional<GameContext> m_gameContext;

    // シーンマネージャー
    Imase::SceneManager<SceneId, GameContext> m_sceneManager;
};