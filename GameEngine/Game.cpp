#include "pch.h"
#include "Game.h"
#include "ImGui/imgui.h"
#include "ImGui/backends/imgui_impl_win32.h"
#include "ImGui/backends/imgui_impl_dx11.h"
#include "InputManager.h"
#include "EngineRenderState.h"
#include "Engine/EditorCamera.h"

extern void ExitGame() noexcept;

using Microsoft::WRL::ComPtr;

/*
 * @brief コンストラクタ
 */
Game::Game() noexcept(false)
{
    m_deviceResources = std::make_unique<DX::DeviceResources>();
    m_deviceResources->RegisterDeviceNotify(this);
}

Game::~Game()
{
    // 依存関係の大きい順に明示的に解放・リセットする
    m_editorUIManager.reset();
    m_editorCamera.reset();
    m_gameApp.reset();

    // D3Dリソースの明示的な解放
    m_gameRenderTarget.Reset();
    m_gameRTV.Reset();
    m_gameSRV.Reset();
    m_gameDepthStencil.Reset();
    m_gameDSV.Reset();

    m_sceneRenderTarget.Reset();
    m_sceneRTV.Reset();
    m_sceneSRV.Reset();
    m_sceneDepthStencil.Reset();
    m_sceneDSV.Reset();

    // ImGuiの解放処理
    if (ImGui::GetCurrentContext())
    {
        ImGui::DestroyPlatformWindows();
    }
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}

/*
 * @brief 初期化
 *
 * @param window ウィンドウハンドル
 * @param width ウィンドウ幅
 * @param height ウィンドウ高さ
 *
 * @return なし
 */
void Game::Initialize(HWND window, int width, int height, std::unique_ptr<IGameApp> gameApp)
{
    // ウィンドウとサイズをデバイスリソースに設定
    m_deviceResources->SetWindow(window, width, height);

    // デバイスリソースの作成
    m_deviceResources->CreateDeviceResources();
    CreateDeviceDependentResources();

    // ウィンドウサイズ依存のリソースを作成
    m_deviceResources->CreateWindowSizeDependentResources();
    CreateWindowSizeDependentResources();

    // ImGuiの初期化
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(window);
    ImGui_ImplDX11_Init(m_deviceResources->GetD3DDevice(), m_deviceResources->GetD3DDeviceContext());

    // ゲーム本体の初期化
    m_gameApp = std::move(gameApp);
    if (m_gameApp)
    {
        m_gameApp->Initialize(m_deviceResources.get(), &m_timer);
    }

    // ゲーム画面用の仮想リソースを作成
    CreateGameScreenResources(m_gameScreenWidth, m_gameScreenHeight);

    // エディタUIマネージャーの初期化
    m_editorUIManager = std::make_unique<EditorUIManager>();
    m_editorUIManager->Initialize();

    // UIマネージャーのイベントを初期化時に繋ぐ
    m_editorUIManager->OnStopPressed = [this]()
    {
        if (m_gameApp)
            m_gameApp->ReloadCurrentScene();
    };

    m_editorUIManager->OnSceneChangeRequested = [this](int sceneId)
    {
        if (m_gameApp)
            m_gameApp->ChangeScene(sceneId);
    };

    m_editorUIManager->OnCreateEmptyObjectRequested = [this]()
    {
        if (m_gameApp)
            m_gameApp->CreateEmptyObject();
    };

    // プレハブがドロップされたときの処理
    m_editorUIManager->OnPrefabDroppedRequested = [this](const std::string& prefabName)
    {
        if (m_gameApp)
            m_gameApp->SpawnPrefabInScene(prefabName);
    };

    // ヒエラルキー上でオブジェクトの親子関係が付け替えられたときの処理（ワールド変換を維持）
    m_editorUIManager->OnReparentObjectRequested = [this](GameObject* child, GameObject* newParent)
    { return m_gameApp ? m_gameApp->ReparentObject(child, newParent, true) : false; };

    // エディタカメラの初期化
    m_editorCamera = std::make_unique<EditorCamera>();
    m_editorCamera->Initialize(DirectX::XMFLOAT3(0.0f, 1.5f, 0.0f));

#ifndef _DEBUG
    EngineRenderState::GetInstance().SetPlaying(true);

#endif
}

#pragma region Frame Update
/**
 * @brief ゲームの更新処理
 *
 * @return なし
 */
void Game::Tick()
{
    InputManager::GetInstance().Update();

    m_timer.Tick([&]() { Update(m_timer); });

    Render();
}

/*
 * @brief ゲームの更新処理
 *
 * @param timer ステップタイマー
 *
 * @return なし
 */
void Game::Update(DX::StepTimer const& timer)
{
    timer;

#ifdef _DEBUG
    // ImGuiのフレーム更新処理
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
#endif

    // キャンバスのサイズをウィンドウの解像度に合わせる
    auto outputSize = m_deviceResources->GetOutputSize();
    int osWidth = outputSize.right - outputSize.left;
    int osHeight = outputSize.bottom - outputSize.top;

    // ゲーム画面の解像度がウィンドウの解像度と異なる場合、ゲーム画面用のリソースを再作成する
    if (osWidth != m_gameScreenWidth || osHeight != m_gameScreenHeight)
    {
        m_gameScreenWidth = osWidth;
        m_gameScreenHeight = osHeight;
        CreateGameScreenResources(m_gameScreenWidth, m_gameScreenHeight);
    }

#ifdef _DEBUG
    // エディタカメラの更新
    if (m_editorCamera)
    {
        m_editorCamera->Update(m_timer);
    }

    // UIの描画処理
    if (m_editorUIManager && m_gameApp)
    {
        m_editorUIManager->RegisteredScenes = m_gameApp->GetEditorScenes();
        m_editorUIManager->Update(this);
    }
#endif

    // ゲーム本体の更新処理
    if (m_gameApp)
    {
        m_gameApp->Update();
    }
}
#pragma endregion

#pragma region Frame Render
/**
 * @brief ゲームの描画処理
 *
 * @return なし
 */
void Game::Render()
{
    // 最初のUpdateが行われるまでは、何もレンダリングしない
    if (m_timer.GetFrameCount() == 0)
    {
        return;
    }

    auto context = m_deviceResources->GetD3DDeviceContext();
    // ビューポートの設定
    D3D11_VIEWPORT vp = {0.0f, 0.0f, static_cast<float>(m_gameScreenWidth), static_cast<float>(m_gameScreenHeight),
                         0.0f, 1.0f};

    m_deviceResources->PIXBeginEvent(L"Render");

#ifdef _DEBUG
    // Scene View用の描画
    ID3D11RenderTargetView* sceneRtv = m_sceneRTV.Get();
    context->OMSetRenderTargets(1, &sceneRtv, m_sceneDSV.Get());

    // 背景を塗りつぶす
    context->ClearRenderTargetView(sceneRtv, DirectX::Colors::DarkSlateGray);
    context->ClearDepthStencilView(m_sceneDSV.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->RSSetViewports(1, &vp);

    // エディタカメラのビュー行列とプロジェクション行列を取得
    if (m_gameApp && m_editorCamera)
    {
        float aspectRatio = static_cast<float>(m_gameScreenWidth) / static_cast<float>(m_gameScreenHeight);
        DirectX::XMMATRIX view = m_editorCamera->GetViewMatrix();
        DirectX::XMMATRIX proj = m_editorCamera->GetProjectionMatrix(DirectX::XM_PIDIV4, aspectRatio, 0.01f, 1000.0f);

        m_gameApp->SetOverrideCamera(view, proj);
        m_gameApp->Render();
    }

    // Game View用の描画
    ID3D11RenderTargetView* gameRtv = m_gameRTV.Get();
    context->OMSetRenderTargets(1, &gameRtv, m_gameDSV.Get());

    // 背景を塗りつぶす
    context->ClearRenderTargetView(gameRtv, DirectX::Colors::CornflowerBlue);
    context->ClearDepthStencilView(m_gameDSV.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->RSSetViewports(1, &vp);

    // ゲーム本体の描画処理
    if (m_gameApp)
    {
        m_gameApp->ClearOverrideCamera();
        m_gameApp->Render();
    }

    m_deviceResources->PIXEndEvent();

    // UIへの描画
    Clear();

    // エンジン側でImGuiを描画する
    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
#else
    // Releaseモードの描画
    auto renderTarget = m_deviceResources->GetRenderTargetView();
    auto depthStencil = m_deviceResources->GetDepthStencilView();

    // 描画先を設定
    context->OMSetRenderTargets(1, &renderTarget, depthStencil);
    context->ClearRenderTargetView(renderTarget, DirectX::Colors::Black);
    context->ClearDepthStencilView(depthStencil, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    // ウィンドウ全体のビューポートを設定
    const auto screenViewport = m_deviceResources->GetScreenViewport();
    context->RSSetViewports(1, &screenViewport);

    // ゲーム本体の描画処理
    if (m_gameApp)
    {
        m_gameApp->ClearOverrideCamera();
        m_gameApp->Render(); // ゲーム画面を直接ウィンドウに描画
    }

    m_deviceResources->PIXEndEvent();
#endif

    // 画面をフリップ
    m_deviceResources->Present();
}

/**
 * @brief 画面クリア処理
 *
 * @return なし
 */
void Game::Clear()
{
    // 描画先を設定
    m_deviceResources->PIXBeginEvent(L"Clear");

    // デバイスコンテキストとレンダーターゲット、深度ステンシルビューを取得
    auto context = m_deviceResources->GetD3DDeviceContext();
    auto renderTarget = m_deviceResources->GetRenderTargetView();
    auto depthStencil = m_deviceResources->GetDepthStencilView();

    // 描画先をクリア
    context->ClearRenderTargetView(renderTarget, DirectX::Colors::Black);
    context->ClearDepthStencilView(depthStencil, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->OMSetRenderTargets(1, &renderTarget, depthStencil);

    // ビューポートを設定
    const auto viewport = m_deviceResources->GetScreenViewport();
    context->RSSetViewports(1, &viewport);

    // ImGuiの描画を行う
    m_deviceResources->PIXEndEvent();
}
#pragma endregion

#pragma region Message Handlers
void Game::OnActivated()
{
} // アプリがアクティブになったときの処理
void Game::OnDeactivated()
{
} // アプリが非アクティブになったときの処理
void Game::OnSuspending()
{
} // アプリがサスペンドされたときの処理

/**
 * @brief アプリが再開されたときの処理
 */
void Game::OnResuming()
{
    m_timer.ResetElapsedTime();
}

/**
 * @brief ウィンドウが移動されたときの処理
 */
void Game::OnWindowMoved()
{
    const auto r = m_deviceResources->GetOutputSize();
    m_deviceResources->WindowSizeChanged(r.right, r.bottom);
}

/**
 * @brief 画面が変更されたときの処理
 */
void Game::OnDisplayChange()
{
    m_deviceResources->UpdateColorSpace();
}

/*
 * @brief ウィンドウサイズが変更されたときの処理
 */
void Game::OnWindowSizeChanged(int width, int height)
{
    if (!m_deviceResources->WindowSizeChanged(width, height))
        return;

    CreateWindowSizeDependentResources();

    // ゲーム本体へ通知
    if (m_gameApp)
    {
        m_gameApp->OnWindowSizeChanged(width, height);
    }
}

/**
 * @brief デフォルトのウィンドウサイズを取得する
 */
void Game::GetDefaultSize(int& width, int& height) const noexcept
{
    width = 1280;
    height = 720;
}
#pragma endregion

#pragma region Direct3D Resources
/**
 * @brief デバイス依存のリソースを作成する
 */
void Game::CreateDeviceDependentResources()
{
}

/**
 * @brief ウィンドウサイズに依存するリソースを作成する
 */
void Game::CreateWindowSizeDependentResources()
{
}

/**
 * @brief デバイスが失われたときの処理
 *
 * @return なし
 */
void Game::OnDeviceLost()
{
    if (m_gameApp)
    {
        m_gameApp->OnDeviceLost();
    }
}

/**
 * @brief デバイスが復元されたときの処理
 *
 * @return なし
 */
void Game::OnDeviceRestored()
{
    CreateDeviceDependentResources();
    CreateWindowSizeDependentResources();

    if (m_gameApp)
    {
        m_gameApp->OnDeviceRestored();
    }
}
#pragma endregion

/**
 * @brief ゲーム画面用のリソースを作成する
 *
 * @param width ゲーム画面の幅
 * @param height ゲーム画面の高さ
 *
 * @return なし
 */
void Game::CreateGameScreenResources(int width, int height)
{
    // デバイスの取得
    auto device = m_deviceResources->GetD3DDevice();

    // 描画先のテクスチャとビューの作成
    D3D11_TEXTURE2D_DESC rtDesc = {};
    rtDesc.Width = width;                                                     // ゲーム画面の幅
    rtDesc.Height = height;                                                   // ゲーム画面の高さ
    rtDesc.MipLevels = 1;                                                     // ミップマップレベル数
    rtDesc.ArraySize = 1;                                                     // 配列サイズ
    rtDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;                               // RGBA形式のフォーマット
    rtDesc.SampleDesc.Count = 1;                                              // サンプル数
    rtDesc.Usage = D3D11_USAGE_DEFAULT;                                       // 使用方法
    rtDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE; // バインドフラグ

    device->CreateTexture2D(&rtDesc, nullptr, m_gameRenderTarget.ReleaseAndGetAddressOf()); // 描画先のテクスチャの作成
    device->CreateRenderTargetView(m_gameRenderTarget.Get(), nullptr,
                                   m_gameRTV.ReleaseAndGetAddressOf()); // 描画先のビューの作成
    device->CreateShaderResourceView(m_gameRenderTarget.Get(), nullptr,
                                     m_gameSRV.ReleaseAndGetAddressOf()); // シェーダーリソースビューの作成

    // 深度バッファの作成
    D3D11_TEXTURE2D_DESC dsDesc = {};
    dsDesc.Width = width;                          // ゲーム画面の幅
    dsDesc.Height = height;                        // ゲーム画面の高さ
    dsDesc.MipLevels = 1;                          // ミップマップレベル数
    dsDesc.ArraySize = 1;                          // 配列サイズ
    dsDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT; // 深度バッファのフォーマット
    dsDesc.SampleDesc.Count = 1;                   // サンプル数
    dsDesc.Usage = D3D11_USAGE_DEFAULT;            // 使用方法
    dsDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;   // バインドフラグ

    device->CreateTexture2D(&dsDesc, nullptr, m_gameDepthStencil.ReleaseAndGetAddressOf()); // 深度バッファの作成
    device->CreateDepthStencilView(m_gameDepthStencil.Get(), nullptr,
                                   m_gameDSV.ReleaseAndGetAddressOf()); // 深度ビューの作成

    // Scene View用のテクスチャと深度バッファも同じサイズで作成する
    device->CreateTexture2D(&rtDesc, nullptr, m_sceneRenderTarget.ReleaseAndGetAddressOf());
    device->CreateRenderTargetView(m_sceneRenderTarget.Get(), nullptr, m_sceneRTV.ReleaseAndGetAddressOf());
    device->CreateShaderResourceView(m_sceneRenderTarget.Get(), nullptr, m_sceneSRV.ReleaseAndGetAddressOf());

    device->CreateTexture2D(&dsDesc, nullptr, m_sceneDepthStencil.ReleaseAndGetAddressOf());
    device->CreateDepthStencilView(m_sceneDepthStencil.Get(), nullptr, m_sceneDSV.ReleaseAndGetAddressOf());
}