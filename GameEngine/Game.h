#pragma once

#include "DeviceResources.h"
#include "StepTimer.h"

#include <memory>
#include <wrl/client.h>

#include "Engine/EditorUIManager.h"
#include "Engine/EditorCamera.h"

#include "IGameApp.h"

// A basic game implementation that creates a D3D11 device and
// provides a game loop.
class Game final : public DX::IDeviceNotify
{
public:
    Game() noexcept(false);
    ~Game();

    Game(Game&&) = default;
    Game& operator=(Game&&) = default;

    Game(Game const&) = delete;
    Game& operator=(Game const&) = delete;

    // Initialization and management
    void Initialize(HWND window, int width, int height, std::unique_ptr<IGameApp> gameApp);

    // Basic game loop
    void Tick();

    // IDeviceNotify
    void OnDeviceLost() override;
    void OnDeviceRestored() override;

    // Messages
    void OnActivated();
    void OnDeactivated();
    void OnSuspending();
    void OnResuming();
    void OnWindowMoved();
    void OnDisplayChange();
    void OnWindowSizeChanged(int width, int height);

    // Properties
    void GetDefaultSize(int& width, int& height) const noexcept;

    // hierarchy
    EditorCamera* GetEditorCamera() const
    {
        return m_editorCamera.get();
    };

    // ゲーム画面用のリソースを取得するための関数
    ID3D11ShaderResourceView* GetGameSRV() const
    {
        return m_gameSRV.Get();
    }
    IGameApp* GetGameApp() const
    {
        return m_gameApp.get();
    }
    int GetGameScreenWidth() const
    {
        return m_gameScreenWidth;
    }
    int GetGameScreenHeight() const
    {
        return m_gameScreenHeight;
    }

    // SceneView用のリソースを取得するための関数
    ID3D11ShaderResourceView* GetSceneSRV() const
    {
        return m_sceneSRV.Get();
    }
    ID3D11RenderTargetView* GetSceneRTV() const
    {
        return m_sceneRTV.Get();
    }
    ID3D11DepthStencilView* GetSceneDSV() const
    {
        return m_sceneDSV.Get();
    }

private:
    void Update(DX::StepTimer const& timer);
    void Render();

    void Clear();

    void CreateDeviceDependentResources();
    void CreateWindowSizeDependentResources();

    // Device resources.
    std::unique_ptr<DX::DeviceResources> m_deviceResources;

    // Rendering loop timer.
    DX::StepTimer m_timer;

    // ゲーム本体のインスタンス
    std::unique_ptr<IGameApp> m_gameApp;

    // ゲーム画面用ステンシルバッファ
private:
    void CreateGameScreenResources(int width, int height);

    // Game View用リソース
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_gameRenderTarget; // レンダーターゲット
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_gameRTV;   // レンダーターゲットビュー
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_gameSRV; // シェーダーリソースビュー
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_gameDepthStencil; // 深度ステンシルバッファ
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_gameDSV;   // 深度ステンシルビュー

    // Scene View用リソース
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_sceneRenderTarget; // レンダーターゲット
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_sceneRTV;   // レンダーターゲットビュー
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_sceneSRV; // シェーダーリソースビュー
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_sceneDepthStencil; // 深度ステンシルバッファ
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_sceneDSV;   // 深度ステンシルビュー

    // エディタUIマネージャー
    std::unique_ptr<EditorUIManager> m_editorUIManager;
    std::unique_ptr<EditorCamera> m_editorCamera;

    // ゲームの解像度
    int m_gameScreenWidth = 1280;
    int m_gameScreenHeight = 720;
};