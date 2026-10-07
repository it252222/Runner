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

class GreedyEscape : public IGameApp
{
public:
    GreedyEscape() noexcept(false);
    virtual ~GreedyEscape() = default;

    void Initialize(DX::DeviceResources* deviceResources, DX::StepTimer* timer) override;
    void Update() override;
    void Render() override;

    void OnDeviceLost() override;
    void OnDeviceRestored() override;
    void OnWindowSizeChanged(int width, int height) override;

    // 空のオブジェクトの生成
    void CreateEmptyObject() override;
    void SpawnPrefabInScene(const std::string& prefabName) override;

    // エンジンからエディタカメラの行列を受け取る関数
    void SetOverrideCamera(DirectX::XMMATRIX view, DirectX::XMMATRIX projection) override;
    void ClearOverrideCamera() override;

    std::vector<EditorSceneInfo> GetEditorScenes() const override
    {
        return {{"Title", static_cast<int>(SceneId::TitleScene)},
                {"Game", static_cast<int>(SceneId::GamesScene)},
                {"Result", static_cast<int>(SceneId::ResultScene)}};
    }

    void ChangeScene(int sceneId) override
    {
        SceneId id = static_cast<SceneId>(sceneId);
        m_currentSceneId = id; // 現在のシーンを記憶
        this->ChangeScene(id); // 下の固有関数を呼ぶ
    }

    void ReloadCurrentScene() override
    {
        this->ChangeScene(m_currentSceneId);
    }

    void ChangeScene(SceneId id);
    std::vector<SelectedObjectInfo> GetHierarchyObjects() const;

    std::vector<SelectedObjectInfo> GetHierarchyObjects() override;

private:
    void CreateDeviceDependentResources();
    void CreateWindowSizeDependentResources();

    DX::DeviceResources* m_deviceResources = nullptr;
    DX::StepTimer* m_timer = nullptr;
    SceneId m_currentSceneId = SceneId::TitleScene;

    std::unique_ptr<DirectX::CommonStates> m_states;
    std::unique_ptr<Imase::DebugRenderer> m_debugRenderer;
    std::optional<GameContext> m_gameContext;
    Imase::SceneManager<SceneId, GameContext> m_sceneManager;

    // ★追加: エディタカメラ上書き用の変数
    bool m_useOverrideCamera = false;
    DirectX::XMMATRIX m_overrideView;
    DirectX::XMMATRIX m_overrideProjection;
};