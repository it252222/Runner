//
// GreedyEscape.cpp
//

#include "pch.h"
#include "GreedyEscape.h"

#include "Scene/GameScene/Game/GameManager.h"
#include "Scene/BaseScene/BaseScene.h"
#include "Scene/TitleScene/TitleScene.h"
#include "Scene/GameScene/GameScene.h"
#include "Scene/ResultScene/ResulutScene.h"
#include "Scene/StageEditor/StageEditorScene.h"
#include "Scene/SceneB/SceneB.h"
#include "InputManager.h"
#include "Scene/GameScene/Game/Component/ItemComponent.h"

using namespace DirectX;
using Microsoft::WRL::ComPtr;

// コンストラクタの名前が壊れていたのを直しました
GreedyEscape::GreedyEscape() noexcept(false) : m_states{}, m_debugRenderer{}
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
void GreedyEscape::Initialize(DX::DeviceResources* deviceResources, DX::StepTimer* timer)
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
    m_gameContext.emplace(*m_timer, *m_deviceResources, *m_states, *m_debugRenderer);

    // 起動シーンの設定
    m_sceneManager.SetFirstScene(SceneId::TitleScene, *m_gameContext);

    PrefabManager::GetInstance().RegisterComponent("Item", []() { return std::make_unique<ItemComponent>(); });
}

#pragma region Frame Update
/*
 * @brief ゲームの更新処理
 *
 * @return なし
 */
void GreedyEscape::Update()
{
    float elapsedTime = float(m_timer->GetElapsedSeconds());

    // TODO: Add your game logic here.
    elapsedTime;

    // キーボードトラッカーの更新
    auto keyboard = InputManager::GetInstance().GetKeyboardState();

    // マウスボタントラッカーの更新
    auto mouse = InputManager::GetInstance().GetMouseState();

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
void GreedyEscape::Render()
{
    // Don't try to render anything before the first Update.
    if (m_timer->GetFrameCount() == 0)
    {
        return;
    }

    m_deviceResources->PIXBeginEvent(L"Render");
    auto context = m_deviceResources->GetD3DDeviceContext();

    // TODO: Add your rendering code here.
    context;

    // シーンを描画する直前に、エディタカメラの視点を適用する
    if (m_useOverrideCamera)
    {
        // ※注意: もし GameContext に SetCamera などの関数があればここで呼び出します
        // 例: m_gameContext->SetCamera(m_overrideView, m_overrideProjection);
    }
    else
    {
        // ゲーム本来のカメラに戻す処理がここに入ります
    }

    // シーンマネージャーの描画
    m_sceneManager.Render(*m_gameContext);

    // デバッグ関連の文字列などを描画
    m_debugRenderer->Render(context, m_states.get());

    m_deviceResources->PIXEndEvent();
}
#pragma endregion

#pragma region Direct3D Resources
/*
 * @brief Direct3Dリソースの作成
 *
 * @return なし
 */
void GreedyEscape::CreateDeviceDependentResources()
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
void GreedyEscape::CreateWindowSizeDependentResources()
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
void GreedyEscape::OnDeviceLost()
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
void GreedyEscape::OnDeviceRestored()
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
void GreedyEscape::OnWindowSizeChanged(int width, int height)
{
    width;
    height;
    // TODO: Game window is being resized.
    CreateWindowSizeDependentResources();
}

/*
* @brief 空のオブジェクトを生成する
* 
* @return 無し
*/
void GreedyEscape::CreateEmptyObject()
{
    // GameManager が生きていれば、実際の生成処理を依頼する
    if (GameManager::GetInstance())
    {
        GameManager::GetInstance()->CreateEmptyObject();
    }
}

void GreedyEscape::SpawnPrefabInScene(const std::string& prefabName)
{
    GameManager::GetInstance()->SpawnPrefabInScene(prefabName);
}

/*
 * @brief シーンを切り替える
 *
 * @param id 切り替えるシーンのID
 *
 * @return なし
 */
void GreedyEscape::ChangeScene(SceneId id)
{
    m_sceneManager.RequestSwitch(id);
}

/*
* @brief オブジェクトのヒエラルキーを渡す
* 
* @return ヒエラルキー
*/
std::vector<SelectedObjectInfo> GreedyEscape::GetHierarchyObjects() const
{
    if (auto* gm = GameManager::GetInstance())
    {
        return gm->GetHierarchyObjects();
    }
    return {};
}
std::vector<SelectedObjectInfo> GreedyEscape::GetHierarchyObjects()
{
    if (auto* gm = GameManager::GetInstance())
        return gm->GetHierarchyObjects();
    return {};
}
#pragma endregion

// エンジンからカメラ上書き命令を受け取る関数の実装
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

        // 逆行列から座標計算
        DirectX::XMVECTOR det;
        DirectX::XMMATRIX invView = DirectX::XMMatrixInverse(&det, view);
        DirectX::XMStoreFloat3(&m_gameContext->overridePos, invView.r[3]);
    }
}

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