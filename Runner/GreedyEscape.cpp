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
#include "Scene/GameScene/Game/Component/ItemComponent.h"
#include "Scene/GameScene/Game/Component/TutorialTextComponent.h"

GreedyEscape::GreedyEscape() noexcept(false) : m_states{}, m_debugRenderer{}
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
    // デバイスリソースとステップタイマーを保存
    m_deviceResources = deviceResources;
    m_timer = timer;

    // デバイス依存リソースとウィンドウサイズ依存リソースを作成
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
    PrefabManager::GetInstance().RegisterComponent("TutorialText",
                                                   []() { return std::make_unique<TutorialTextComponent>(); });
}

/**
 * @brief 更新処理
 */
#pragma region Frame Update
void GreedyEscape::Update()
{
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
    // フレームカウントが0の場合は描画をスキップ
    if (m_timer->GetFrameCount() == 0)
    {
        return;
    }

    // PIXイベントの開始
    m_deviceResources->PIXBeginEvent(L"Render");
    auto context = m_deviceResources->GetD3DDeviceContext();

    // シーンマネージャーの描画
    m_sceneManager.Render(*m_gameContext);

    // デバッグレンダラーの描画
    m_debugRenderer->Render(context, m_states.get());

    // PIXイベントの終了
    m_deviceResources->PIXEndEvent();
}
#pragma endregion

/**
 * @brief デバイス依存リソースの作成
 */
#pragma region Direct3D Resources
void GreedyEscape::CreateDeviceDependentResources()
{
    // デバイスが存在しない場合は処理を中断
    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();

    // デバッグレンダラーと共通ステートの作成
    m_debugRenderer = std::make_unique<Imase::DebugRenderer>(device, context, L"Resources/Font/SegoeUI_18.spritefont");
    m_states = std::make_unique<DirectX::CommonStates>(device);
}

/**
 * @brief ウィンドウサイズ依存リソースの作成
 */
void GreedyEscape::CreateWindowSizeDependentResources()
{
    // ゲームコンテキストが存在しない場合は処理を中断
    if (!m_gameContext)
    {
        return;
    }
    // ウィンドウサイズ変更をシーンマネージャーに通知
    m_sceneManager.OnWindowSizeChanged(*m_gameContext);
}

/**
 * @brief デバイスロスト時の処理
 */
void GreedyEscape::OnDeviceLost()
{
    // デバッグレンダラーと共通ステートを解放
    if (m_gameContext)
    {
        m_sceneManager.OnDeviceLost(*m_gameContext);
    }

    // デバッグレンダラーと共通ステートを解放
    m_debugRenderer.reset();
    m_states.reset();
}

/**
 * @brief デバイス復元時の処理
 */
void GreedyEscape::OnDeviceRestored()
{
    // デバイス依存リソースとウィンドウサイズ依存リソースを再作成
    CreateDeviceDependentResources();
    CreateWindowSizeDependentResources();

    // デバイス復元をシーンマネージャーに通知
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
void GreedyEscape::OnWindowSizeChanged(int /*width*/, int /*height*/)
{
    // ウィンドウサイズ変更をシーンマネージャーに通知
    CreateWindowSizeDependentResources();
}

/**
 * @brief 空のオブジェクトを生成する
 */
void GreedyEscape::CreateEmptyObject()
{
    // ゲームマネージャーが存在する場合は空のオブジェクトを生成する
    if (auto* gm = GameManager::GetInstance())
    {
        gm->CreateEmptyObject();
    }
}

/**
 * @brief プレハブをシーンにスポーンする
 * @param prefabName プレハブ名
 */
void GreedyEscape::SpawnPrefabInScene(const std::string& prefabName)
{
    // ゲームマネージャーが存在する場合はプレハブをシーンにスポーンする
    if (auto* gm = GameManager::GetInstance())
    {
        gm->SpawnPrefabInScene(prefabName);
    }
}

/**
 * @brief オブジェクトの親子関係を付け替える
 *
 * @param child 移動する子オブジェクト
 * @param newParent 新しい親オブジェクト
 * @param keepWorldTransform ワールド変換を維持するかどうか
 * @return 付け替えに成功した場合はtrue
 */
bool GreedyEscape::ReparentObject(GameObject* child, GameObject* newParent, bool keepWorldTransform)
{
    // ゲームマネージャーが存在する場合は親子関係の付け替えを委譲する
    if (auto* gm = GameManager::GetInstance())
    {
        return gm->ReparentObject(child, newParent, keepWorldTransform);
    }
    return false;
}

/**
 * @brief シーンを切り替える
 *
 * @param id シーンID
 */
void GreedyEscape::ChangeScene(SceneId id)
{
    // シーンマネージャーにシーン切り替えをリクエストする
    m_sceneManager.RequestSwitch(id);
}

/**
 * @brief ヒエラルキーオブジェクトを取得する
 *
 * @return 選択オブジェクト情報のベクター
 */
std::vector<SelectedObjectInfo> GreedyEscape::GetHierarchyObjects() const
{
    // ゲームマネージャーが存在する場合はヒエラルキーオブジェクトを取得する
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
    return static_cast<const GreedyEscape*>(this)->GetHierarchyObjects();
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
    // ゲームコンテキストが存在する場合は上書きカメラ情報を設定
    if (m_gameContext)
    {
        // 上書きカメラを有効化し、ビュー行列とプロジェクション行列を設定
        m_gameContext->hasOverrideCamera = true;
        m_gameContext->overrideView = view;
        m_gameContext->overrideProj = projection;

        // ビュー行列の逆行列を計算してカメラ位置を取得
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
    // ゲームコンテキストが存在する場合は上書きカメラ情報をクリア
    if (m_gameContext)
    {
        m_gameContext->hasOverrideCamera = false;
    }
}

std::unique_ptr<IGameApp> CreateGameApp()
{
    // GreedyEscapeのインスタンスを生成して返す
    return std::make_unique<GreedyEscape>();
}