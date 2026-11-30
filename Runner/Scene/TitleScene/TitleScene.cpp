#include "pch.h"
#include "TitleScene.h"
#include "TextRenderer.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include "../GameScene/Game/Stage/Stage.h"
#include "../GameEngine/EngineRenderState.h"

using namespace DirectX;

/**
 * @brief シーンの更新処理を行う
 * 
 * @param sceneController シーン切り替え用コントローラー
 * @param gameContext ゲーム全体の共有データ
 */
void TitleScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    // 設定UIが開いている場合は、設定UIの更新処理を優先する
    if (m_isSettingsOpen)
    {
        // 設定UIの更新処理
        auto res = m_settingsUI->Update(gameContext, false);
        if (res == SettingsUI::Result::Close)
        {
            // 設定UIを閉じる
            m_isSettingsOpen = false;
            m_title.ResetSettingsClicked();
        }
        return;
    }

    // タイトル画面の更新処理
    m_title.Update(gameContext);

    // 設定ボタンが押された場合は、設定UIを開く
    if (m_title.IsSettingsClicked())
    {
        // 設定UIを開く
        m_isSettingsOpen = true;
        m_settingsUI->ResetState();
    }

    // デバッグ描画用のレンダラーを取得
    Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

    // 非同期でのリソース読み込みが完了しているか確認
    if (m_isLoading)
    {
        if (m_loadTask.valid() && m_loadTask.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
        {
            m_isLoading = false;
        }
    }

    // ロード中でなければ、タイトル画面のボタンの状態でシーン遷移を行う
    if (!m_isLoading)
    {
        if (m_title.IsTutorialClicked())
        {
            sceneController.RequestSwitch(SceneId::TutorialScene); // チュートリアル
        }
        else if (m_title.IsStartClicked())
        {
            sceneController.RequestSwitch(SceneId::GamesScene); // ゲーム
        }
        else if (m_title.IsEditClicked())
        {
            sceneController.RequestSwitch(SceneId::StageEditorScene); // ステージエディタ
        }
    }

    // 終了ボタンが押された場合は、アプリケーションを終了する
    if (m_title.IsExitClicked())
    {
        PostQuitMessage(0);
    }

    // オーディオマネージャーの更新
    AudioManager::GetInstance().Update();

    debugRenderer.DrawText({0.0f, 0.0f}, L"TitleScene");
    
    // Async読み込み中かの確認
    if (m_isLoading)
    {
        debugRenderer.DrawText({0.0f, LOADING_TEXT_OFFSET_Y}, L"Loading Level & Resources...");
    }
}

/**
 * @brief シーンの描画処理を行う
 * 
 * @param gameContext ゲーム全体の共有データ
 */
void TitleScene::Render(GameContext& gameContext)
{
    // コンテキストの取得
    auto context3D = gameContext.deviceResources.GetD3DDeviceContext();
    auto rtv = gameContext.deviceResources.GetRenderTargetView();
    auto dsv = gameContext.deviceResources.GetDepthStencilView();

    const float clearColor[4] = {CLEAR_COLOR_R, CLEAR_COLOR_G, CLEAR_COLOR_B, 1.0f};
    context3D->ClearRenderTargetView(rtv, clearColor);
    context3D->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);

    // タイトル要素の描画
    m_title.Render(gameContext, m_textRenderer.get(), m_titleTextRenderer.get());

    // 設定画面の描画
    if (m_isSettingsOpen && m_settingsUI)
    {
        m_settingsUI->Draw(gameContext, m_textRenderer.get(), false);
    }
}

/**
 * @brief シーン切り替え時に呼び出される初期化関数
 * 
 * @param gameContext ゲーム全体の共有データ
 */
void TitleScene::OnEnter(GameContext& gameContext)
{
    // テキストレンダラーの呼び出し
    m_textRenderer = std::make_unique<TextRenderer>();
    m_titleTextRenderer = std::make_unique<TextRenderer>();

    // テキストレンダラーの初期化
    m_textRenderer->Initialize(gameContext.deviceResources.GetD3DDevice(), L"Resources/font/Lubrifont_18.spritefont");
    m_titleTextRenderer->Initialize(gameContext.deviceResources.GetD3DDevice(), L"Resources/font/Lubrifont_54.spritefont");

    // タイトルの初期化
    m_title.Initialize(gameContext, m_textRenderer.get());

    // 設定画面の初期化
    m_settingsUI = std::make_unique<SettingsUI>();
    m_settingsUI->Initialize(gameContext);
    m_isSettingsOpen = false;

    // タイトルBGMの作成
    AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/TitleBGM.wav", BGM_VOLUME);

    // デバイスの取得
    auto device = gameContext.deviceResources.GetD3DDevice();
    m_isLoading = true;

    // ステージパスの設定、
    std::vector<std::string> paths = {"Resources/Stage/Floor_1.csv", "Resources/Stage/Floor_2.csv",
                                      "Resources/Stage/Floor_3.csv", "Resources/Stage/Floor_4.csv"};

    // 事前ロード事項
    m_loadTask = std::async(std::launch::async,
                            [device, paths, &gameContext]()
                            {
                                // モデルの読み込みの準備
                                auto& rm = ResourceManager::GetInstance();
                                DirectX::EffectFactory fx(device);
                                fx.SetDirectory(L"Resources/Models");

                                // 敵やアイテムの読み込み
                                rm.GetModel(device, L"Resources/Models/Walking.sdkmesh", fx);
                                rm.GetAnimation(L"Resources/Models/Walking.sdkmesh_anim");
                                rm.GetModel(device, L"Resources/Models/Utah_Teapot.sdkmesh", fx);
                                rm.GetModel(device, L"Resources/Models/GoldenBar.cmo", fx);
                                rm.GetModel(device, L"Resources/Models/Fuse.cmo", fx);

                                // ステージの初期化
                                Stage tempStage;
                                tempStage.Initialize(gameContext, paths);
                            });
}