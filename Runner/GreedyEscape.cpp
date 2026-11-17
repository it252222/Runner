#include "pch.h"
#include "GreedyEscape.h"

#include "Scene/GameScene/Game/GameManager.h"
#include "Scene/BaseScene/BaseScene.h"
#include "Scene/TitleScene/TitleScene.h"
#include "Scene/TutorialScene/TutorialScene.h"
#include "Scene/GameScene/GameScene.h"
#include "Scene/ResultScene/ResulutScene.h"
#include "Scene/GameOverScene/GameOverScene.h"
#include "Scene/StageEditor/StageEditorScene.h"
#include "InputManager.h"
#include "Scene/GameScene/Game/Component/ItemComponent.h"
#include "Scene/GameScene/Game/Component/TutorialTextComponent.h"

using namespace DirectX;
using Microsoft::WRL::ComPtr;

GreedyEscape::GreedyEscape() noexcept(false)
    : m_states{}, m_debugRenderer{}, m_overrideView(XMMatrixIdentity()), m_overrideProjection(XMMatrixIdentity())
{
}

/**
 * @brief 初期化処理
 * 
 * @param deviceResources デバイスリソース
 * @param timer ステップタイマー
 */
void GreedyEscape::Initialize(DX::DeviceResources* deviceResources, DX::StepTimer* timer)
{
    m_deviceResources = deviceResources;
    m_timer = timer;

    CreateDeviceDependentResources();
    CreateWindowSizeDependentResources();

    // シーンの登録
    m_sceneManager.RegisterScene<BaseScene>(SceneId::BaseScene);
    m_sceneManager.RegisterScene<TitleScene>(SceneId::TitleScene);
    m_sceneManager.RegisterScene<TutorialScene>(SceneId::TutorialScene);
    m_sceneManager.RegisterScene<GamesScene>(SceneId::GamesScene);
    m_sceneManager.RegisterScene<ResulutScene>(SceneId::ResultScene);
    m_sceneManager.RegisterScene<GameOverScene>(SceneId::GameOverScene);
    m_sceneManager.RegisterScene<StageEditorScene>(SceneId::StageEditorScene);

    // ゲームコンテキストの設定
    m_gameContext.emplace(*m_timer, *m_deviceResources, *m_states, *m_debugRenderer);

    // 起動シーンの設定
    m_sceneManager.SetFirstScene(SceneId::TitleScene, *m_gameContext);

    PrefabManager::GetInstance().RegisterComponent("Item", []() { return std::make_unique<ItemComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("TutorialText",[]() { return std::make_unique<TutorialTextComponent>(); });
}

/**
 * @brief 更新処理
 */
#pragma region Frame Update
void GreedyEscape::Update()
{
    float elapsedTime = float(m_timer->GetElapsedSeconds());
    elapsedTime;

    // キーボード状態の取得
    auto keyboard = InputManager::GetInstance().GetKeyboardState();

    // マウス状態の取得
    auto mouse = InputManager::GetInstance().GetMouseState();

    // シーンマネージャーの更新
    m_sceneManager.Update(*m_gameContext);
}
#pragma endregion

/**
 * @brief 描画処理
 */
#pragma region Frame Render
void GreedyEscape::Render()
{
    if (m_timer->GetFrameCount() == 0)
    {
        return;
    }

    m_deviceResources->PIXBeginEvent(L"Render");
    auto context = m_deviceResources->GetD3DDeviceContext();

    context;

    if (m_useOverrideCamera)
    {
    }
    else
    {
    }

    // シーンマネージャーの描画
    m_sceneManager.Render(*m_gameContext);

    // デバッグレンダラーの描画
    m_debugRenderer->Render(context, m_states.get());

    m_deviceResources->PIXEndEvent();
}
#pragma endregion

/**
 * @brief デバイス依存リソースの作成
 */
#pragma region Direct3D Resources
void GreedyEscape::CreateDeviceDependentResources()
{
    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();

    m_debugRenderer = std::make_unique<Imase::DebugRenderer>(device, context, L"Resources/Font/SegoeUI_18.spritefont");
    m_states = std::make_unique<CommonStates>(device);
}

/**
 * @brief ウィンドウサイズ依存リソースの作成
 */
void GreedyEscape::CreateWindowSizeDependentResources()
{
    if (!m_gameContext)
    {
        return;
    }
    m_sceneManager.OnWindowSizeChanged(*m_gameContext);
}

/**
 * @brief デバイスロスト時の処理
 */
void GreedyEscape::OnDeviceLost()
{
    if (m_gameContext)
    {
        m_sceneManager.OnDeviceLost(*m_gameContext);
    }

    m_debugRenderer.reset();
    m_states.reset();
}

/**
 * @brief デバイス復元時の処理
 */
void GreedyEscape::OnDeviceRestored()
{
    CreateDeviceDependentResources();
    CreateWindowSizeDependentResources();

    if (m_gameContext)
    {
        m_sceneManager.OnDeviceRestored(*m_gameContext);
    }
}

/**
 * @brief ウィンドウサイズ変更時の処理
 * 
 * @param width 幅
 * @param height 高さ
 */
void GreedyEscape::OnWindowSizeChanged(int width, int height)
{
    width;
    height;
    CreateWindowSizeDependentResources();
}

/**
 * @brief 空のオブジェクトを生成する
 */
void GreedyEscape::CreateEmptyObject()
{
    if (GameManager::GetInstance())
    {
        GameManager::GetInstance()->CreateEmptyObject();
    }
}

/**
 * @brief プレハブをシーンにスポーンする
 * @param prefabName プレハブ名
 */
void GreedyEscape::SpawnPrefabInScene(const std::string& prefabName)
{
    GameManager::GetInstance()->SpawnPrefabInScene(prefabName);
}

/**
 * @brief シーンを切り替える
 * 
 * @param id シーンID
 */
void GreedyEscape::ChangeScene(SceneId id)
{
    m_sceneManager.RequestSwitch(id);
}

/**
 * @brief ヒエラルキーオブジェクトを取得する
 * 
 * @return 選択オブジェクト情報のベクター
 */
std::vector<SelectedObjectInfo> GreedyEscape::GetHierarchyObjects() const
{
    if (auto* gm = GameManager::GetInstance())
    {
        return gm->GetHierarchyObjects();
    }
    return {};
}

/**
 * @brief ヒエラルキーオブジェクトを取得する
 * @return 選択オブジェクト情報のベクター
 */
std::vector<SelectedObjectInfo> GreedyEscape::GetHierarchyObjects()
{
    if (auto* gm = GameManager::GetInstance())
        return gm->GetHierarchyObjects();
    return {};
}
#pragma endregion

/**
 * @brief 上書きカメラを設定する
 * 
 * @param view ビュー行列
 * @param projection プロジェクション行列
 */
void GreedyEscape::SetOverrideCamera(DirectX::XMMATRIX view, DirectX::XMMATRIX projection)
{
    m_useOverrideCamera = true;
    m_overrideView = view;
    m_overrideProjection = projection;

    if (m_gameContext)
    {
        m_gameContext->hasOverrideCamera = true;
        m_gameContext->overrideView = view;
        m_gameContext->overrideProj = projection;

        DirectX::XMVECTOR det;
        DirectX::XMMATRIX invView = DirectX::XMMatrixInverse(&det, view);
        DirectX::XMStoreFloat3(&m_gameContext->overridePos, invView.r[3]);
    }
}

/**
 * @brief 上書きカメラを解除する
 */
void GreedyEscape::ClearOverrideCamera()
{
    m_useOverrideCamera = false;

    if (m_gameContext)
    {
        m_gameContext->hasOverrideCamera = false;
    }
}

std::unique_ptr<IGameApp> CreateGameApp()
{
    return std::make_unique<GreedyEscape>();
}