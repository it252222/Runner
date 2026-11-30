#pragma once

#include "../GameEngine/IGameApp.h"
#include "../GameEngine/DeviceResources.h"
#include "../GameEngine/StepTimer.h"

#include <memory>
#include <optional>

#include "ImaseLib/DebugRenderer.h"
#include "ImaseLib/SceneManager.h"
#include "GameContext.h"
#include "Scene/SceneId.h"
#include "Scene/GameScene/Game/GameManager.h"

#include <Keyboard.h>
#include <Mouse.h>
#include <CommonStates.h>

// ゲームアプリケーションのメインクラス
class GreedyEscape : public IGameApp
{
public:
    GreedyEscape() noexcept(false);
    virtual ~GreedyEscape() = default;

    // IGameAppの初期化処理
    void Initialize(DX::DeviceResources* deviceResources, DX::StepTimer* timer) override;
    void Update() override;
    void Render() override;

    // デバイスの状態変化に応じた処理
    void OnDeviceLost() override;
    void OnDeviceRestored() override;
    void OnWindowSizeChanged(int width, int height) override;

    // IGameAppのエディタ機能
    void CreateEmptyObject() override;
    void SpawnPrefabInScene(const std::string& prefabName) override;

    // IGameAppのカメラ上書き機能
    void SetOverrideCamera(DirectX::XMMATRIX view, DirectX::XMMATRIX projection) override;
    void ClearOverrideCamera() override;

    // IGameAppのシーン管理機能
    std::vector<EditorSceneInfo> GetEditorScenes() const override
    {
        return {{"Title", static_cast<int>(SceneId::TitleScene)},
                {"Tutorial", static_cast<int>(SceneId::TutorialScene)},
                {"Game", static_cast<int>(SceneId::GamesScene)},
                {"Result", static_cast<int>(SceneId::ResultScene)}, 
        };
    }

    // IGameAppのシーン切り替え機能
    void ChangeScene(int sceneId) override
    {
        SceneId id = static_cast<SceneId>(sceneId);
        m_currentSceneId = id;
        this->ChangeScene(id);
    }

    // IGameAppのシーンリロード機能
    void ReloadCurrentScene() override
    {
        this->ChangeScene(m_currentSceneId);
    }

    // IGameAppのヒエラルキー情報取得機能
    void ChangeScene(SceneId id);
    std::vector<SelectedObjectInfo> GetHierarchyObjects() const;
    std::vector<SelectedObjectInfo> GetHierarchyObjects() override;

private:
    // デバイス依存リソースとウィンドウサイズ依存リソースの作成
    void CreateDeviceDependentResources();
    void CreateWindowSizeDependentResources();

    DX::DeviceResources* m_deviceResources = nullptr; // デバイスリソースポインタ
    DX::StepTimer* m_timer = nullptr;                 // タイマーポインタ
    SceneId m_currentSceneId = SceneId::TitleScene;   // 現在のシーンID

    std::unique_ptr<DirectX::CommonStates> m_states;          // コモンステート
    std::unique_ptr<Imase::DebugRenderer> m_debugRenderer;    // デバッグレンダラー
    std::optional<GameContext> m_gameContext;                 // ゲームコンテキスト
    Imase::SceneManager<SceneId, GameContext> m_sceneManager; // シーンマネージャー

    bool m_useOverrideCamera = false;       // カメラ上書き使用フラグ
    DirectX::XMMATRIX m_overrideView;       // 上書きビュー行列
    DirectX::XMMATRIX m_overrideProjection; // 上書きプロジェクション行列
};