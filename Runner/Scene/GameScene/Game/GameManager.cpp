#include "pch.h"
#include "GameManager.h"
#include <algorithm>
#include <cfloat>
#include <cstdlib>
#include <utility>

#include "../GameEngine/EngineRenderState.h"

#include "../GameEngine/Engine/System/EditorObjectUtils.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include "System/LightManager.h"
#include "Stage/MapManager.h"
#include "System/GameInitializer.h"
#include "System/CollisionRenderer.h"

#include "GameComponents.h"
#include "InputManager.h"

namespace
{
    // アイテムドロップ位置のランダム化
    constexpr int DROP_RANDOM_RESOLUTION = 100; // 乱数の分解能
    constexpr float DROP_RANDOM_CENTER = 0.5f;  // 中心化するための値

    // テキスト色
    const DirectX::SimpleMath::Color POPUP_TEXT_COLOR(1.f, 1.f, 1.f, 1.f);

    /**
     * @brief -0.5 〜 +0.5 の範囲のランダムな値を返す
     * @return 中心化されたランダム値
     */
    float RandomCenteredOffset()
    {
        return (static_cast<float>(rand() % DROP_RANDOM_RESOLUTION) / DROP_RANDOM_RESOLUTION) - DROP_RANDOM_CENTER;
    }
}

std::vector<std::shared_ptr<Item>> GameManager::s_carriedItems;
GameManager* GameManager::s_instance = nullptr;

GameManager::GameManager() : m_isPlayerEscaped(false)
{
    s_instance = this;
}
GameManager::~GameManager()
{
    if (s_instance == this)
    {
        s_instance = nullptr;
    }
}

/**
 * @brief ゲームマネージャーの初期化処理
 *
 * @param gameContext ゲーム全体の共有データを保持するゲームコンテキスト
 * @param mapConfigPath 読み込むマップ設定ファイルのパス
 * @param isTutorial チュートリアルモードかどうか
 */
void GameManager::Initialize(GameContext& gameContext, const std::string& mapConfigPath, bool isTutorial)
{
    m_currentMapPath = mapConfigPath;
    m_isTutorialMode = isTutorial;

    // 必要なコンポーネントのシステムへの登録と、プレハブの読み込みを行う
    GameInitializer::RegisterComponentsAndLoadPrefabs();

    // プレイヤーの持ち越しアイテム状態をリセット
    s_carriedItems.clear();

    // マップ設定をJSONからロード
    MapManager::GetInstance().LoadMapConfig(m_currentMapPath);

    if (!MapManager::GetInstance().HasMapData())
        return; // マップデータが存在しない場合は初期化を中断

    const MapData& currentMap = MapManager::GetInstance().GetCurrentMapData();
    auto device = gameContext.deviceResources.GetD3DDevice();
    auto deviceContext = gameContext.deviceResources.GetD3DDeviceContext();

    // ステージ環境の構築
    // CSVから壁などの情報を読み込み、ステージモデルを初期化
    m_stage = std::make_unique<Stage>();
    m_stage->Initialize(gameContext, currentMap.csvPaths, !m_isTutorialMode);

    // 床の初期化
    m_floor = std::make_unique<Floor>();
    m_floor->Initialize(device, deviceContext, false);

    // 天井の初期化
    m_ceiling = std::make_unique<Floor>();
    m_ceiling->Initialize(device, deviceContext, true);

    // 水たまりなどの床反射を描画するための反射マップの準備
    m_reflectionMap = std::make_unique<ReflectionMap>();
    m_reflectionMap->Initialize(device, gameContext.deviceResources.GetOutputSize().right,
                                gameContext.deviceResources.GetOutputSize().bottom);

    // キャラクターの配置
    // プレイヤーの初期化
    m_player = std::make_unique<Player>();
    if (m_player)
    {
        PrefabManager::GetInstance().ApplyPrefab(m_player.get(), gameContext, "Player");
        m_player->Initialize(gameContext, currentMap.playerStart, currentMap.playerStartYaw);
    }

    // マップデータに定義されている敵キャラクターを全て初期化し、リストに追加
    m_enemies.clear();
    m_enemies.reserve(currentMap.enemies.size());
    for (const auto& enemyData : currentMap.enemies)
    {
        auto enemy = std::make_unique<Enemy>();
        enemy->Initialize(gameContext, enemyData.startPos);
        m_enemies.push_back(std::move(enemy));
    }

    // 動的オブジェクトの配置
    for (const auto& pInfo : currentMap.prefabs)
    {
        if (auto prefab = PrefabManager::GetInstance().Instantiate(gameContext, pInfo.name, pInfo.position))
        {
            prefab->SetRotation(DirectX::SimpleMath::Vector3(pInfo.rotation.x, pInfo.rotation.y, pInfo.rotation.z));

            // コンポーネントのデータがあれば適用する
            if (!pInfo.componentOverrides.empty() && pInfo.componentOverrides.is_array())
            {
                for (const auto& compData : pInfo.componentOverrides)
                {
                    std::string typeName = compData.value("type", "");
                    // 対象のコンポーネントを探して、LoadFromJson を呼び出す
                    for (auto& comp : prefab->GetAllComponents())
                    {
                        if (comp->GetTypeName() == typeName)
                        {
                            comp->LoadFromJson(compData);
                            break;
                        }
                    }
                }
            }

            if (pInfo.children.is_array())
            {
                while (!prefab->GetChildren().empty())
                {
                    prefab->RemoveChild(prefab->GetChildren().back().get());
                }
                for (const auto& childJson : pInfo.children)
                {
                    if (auto childObj = GameObject::DeserializeFromJson(gameContext, childJson))
                    {
                        prefab->AddChild(std::move(childObj));
                    }
                }
            }

            m_stage->m_dynamicObjects.push_back(std::move(prefab));
        }
    }

    // UIおよび描画関連の初期化
    m_uiManager = std::make_unique<UIManager>();
    m_uiManager->Initialize(gameContext, m_stage.get());

    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(deviceContext);
    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(device, FONT_PATH);

    // フェード効果などの単色描画に使用する共有テクスチャを取得
    m_whiteTexture = ResourceManager::GetInstance().GetWhiteTexture(device);

    // システムフラグの初期設定
    m_settingsUI = std::make_unique<SettingsUI>();
    m_settingsUI->Initialize(gameContext);

    m_isSettingsOpen = false;
    m_returnToTitle = false;
    m_isPlayerEscaped = false;
}

/**
 * @brief 毎フレームの更新処理
 *
 * @param gameContext ゲームコンテキスト
 */
void GameManager::Update(GameContext& gameContext)
{
    auto& input = InputManager::GetInstance();

    m_currentGameContext = &gameContext;
    float dt = static_cast<float>(gameContext.timer.GetElapsedSeconds());

    // エディタやポーズ中なら、キャラクター類などのメインゲームロジックは更新しない
    if (!EngineRenderState::GetInstance().IsPlaying() || m_isPaused)
    {
        return;
    }

    // 動的オブジェクトのロジックを更新
    if (m_stage)
    {
        auto objectsCopy = m_stage->m_dynamicObjects;
        for (auto& obj : objectsCopy)
        {
            if (obj && obj->GetParent() == nullptr)
            {
                obj->Update(dt, m_stage.get());
            }
        }
    }

    // 入力処理：設定画面の開閉
    // ESCキーが押された瞬間を判定する
    if (input.IsKeyDown(DirectX::Keyboard::Escape))
    {
        m_isSettingsOpen = !m_isSettingsOpen;
        if (m_isSettingsOpen)
            m_settingsUI->ResetState(); // 開いた瞬間にUIの状態をリセット
    }

    // 設定画面が開いている間はゲームの進行を止め、設定UIのみを更新する
    if (m_isSettingsOpen)
    {
        while (ShowCursor(TRUE) < 0)
            ; // マウスカーソルを強制表示
        auto res = m_settingsUI->Update(gameContext, true);

        if (res == SettingsUI::Result::Close)
            m_isSettingsOpen = false; // 「閉じる」ボタンが押された
        if (res == SettingsUI::Result::ReturnToTitle)
            m_returnToTitle = true; // 「タイトルに戻る」が押された

        return;
    }

    // ヒットボックス表示切替
    if (input.IsKeyDown(DirectX::Keyboard::F3))
    {
        m_showHitboxes = !m_showHitboxes;
    }

    if (!m_player || !m_stage)
        return;

    // プレイヤーの更新
    m_player->Update(gameContext, m_stage.get());

    // インベントリから捨てられたアイテムを抽出し、プレイヤーの足元にばらまく
    auto droppedItems = m_player->GetInventory().GetAndClearDroppedItems();
    for (const auto& item : droppedItems)
    {
        DirectX::XMFLOAT3 dropPos = m_player->GetWorldPosition();
        dropPos.y += ITEM_DROP_Y_OFFSET; // 床に埋まらないように浮かせる
        // ランダムな方向に少し散らす
        dropPos.x += RandomCenteredOffset() * ITEM_DROP_SCATTER;
        dropPos.z += RandomCenteredOffset() * ITEM_DROP_SCATTER;

        // プレハブとしてシーンに再生成する
        auto prefab = PrefabManager::GetInstance().Instantiate(gameContext, item->GetName(), dropPos);
        if (prefab)
            m_stage->m_dynamicObjects.push_back(std::move(prefab));
    }

    // 現在プレイヤーがいる階層インデックスを取得
    int playerFloor = m_stage->GetFloorIndex(m_player->GetWorldPosition().y);

    // 敵の更新と衝突判定
    for (auto& enemy : m_enemies)
    {
        DirectX::XMFLOAT3 ePos = enemy->GetWorldPosition();

        // 処理負荷軽減のため、プレイヤーと階層が大きく離れている敵は更新しない
        if (std::abs(m_stage->GetFloorIndex(ePos.y) - playerFloor) > ACTIVE_FLOOR_RANGE)
            continue;

        enemy->Update(gameContext, m_stage.get(), m_player.get());
    }

    // プレイヤーが生存中なら、敵との距離を測り捕獲判定を行う
    if (!m_player->GetIsDead())
    {
        DirectX::XMFLOAT3 pPos = m_player->GetWorldPosition();
        constexpr float catchDistSq = ENEMY_CATCH_DISTANCE * ENEMY_CATCH_DISTANCE;
        for (auto& enemy : m_enemies)
        {
            DirectX::XMFLOAT3 ePos = enemy->GetWorldPosition();
            float dx = pPos.x - ePos.x, dy = pPos.y - ePos.y, dz = pPos.z - ePos.z;

            // 一定距離以内に近づいたらゲームオーバー処理へ
            if (dx * dx + dy * dy + dz * dz < catchDistSq)
            {
                m_player->CatchByEnemy(enemy->GetFacePosition());
                break;
            }
        }
    }

    // UIとギミックの更新
    // UI上のレーダー等に表示するため、全ての敵の位置をリスト化（バッファを再利用して動的確保を抑制）
    m_enemyPositions.clear();
    m_enemyPositions.reserve(m_enemies.size());
    for (auto& enemy : m_enemies)
    {
        m_enemyPositions.push_back(enemy->GetWorldPosition());
    }

    m_uiManager->Update(gameContext, m_player.get(), m_enemyPositions);

    // エレベーターのインタラクトフラグを初期化
    m_canInteractElevator = false;

    // ステージにエレベーターが存在する場合の処理
    if (auto* elevator = m_stage->GetElevator())
    {
        elevator->Update(dt);

        // カメラの位置と向きを取得
        DirectX::XMFLOAT3 cameraPos = m_player->GetCamera()->GetPosition();
        DirectX::XMMATRIX view = m_player->GetCamera()->GetViewMatrix();

        // ビュー行列からカメラの前方ベクトルを抽出する
        DirectX::XMFLOAT4X4 v;
        DirectX::XMStoreFloat4x4(&v, view);
        DirectX::SimpleMath::Vector3 camForward(v._13, v._23, v._33);

        // カメラがエレベーターのボタンを向いているかを判定
        m_canInteractElevator = elevator->IsLookingAtButton(cameraPos, camForward);

        // ボタンを見ている状態でFキーが押されたら脱出シーケンスをトリガー
        if (input.GetAction("Interact"))
        {
            elevator->TryInteract(cameraPos, camForward);
        }

        // 画面の暗転が閾値を超えたらクリアとみなす
        if (elevator->GetFadeAlpha() >= ESCAPE_FADE_THRESHOLD)
        {
            m_isPlayerEscaped = true;
        }
    }
}

/**
 * @brief 毎フレームの描画処理
 *
 * @param gameContext ゲームコンテキスト
 */
void GameManager::Render(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    auto size = gameContext.deviceResources.GetOutputSize();
    if (size.right <= 0 || size.bottom <= 0)
        return;

    DirectX::XMMATRIX proj;
    DirectX::XMMATRIX mainView;
    DirectX::XMFLOAT3 cameraPos;
    DirectX::XMFLOAT3 lightPos = {};
    DirectX::XMFLOAT3 lightColor = {1.0f, 1.0f, 1.0f};
    float lightRange = LEGACY_LIGHT_RANGE_DEFAULT;

    // カメラと環境光
    if (gameContext.hasOverrideCamera)
    {
        // デバッグやマップ編集用に俯瞰できる広域カメラと、全体を照らす広範囲ライトを使用する
        mainView = gameContext.overrideView;
        proj = gameContext.overrideProj;
        cameraPos = gameContext.overridePos;

        lightPos = gameContext.overridePos;
        lightColor = DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f);
        lightRange = EDITOR_LIGHT_RANGE;

        // エディタカメラ時は視認性を確保するためFogを無効化
        gameContext.fogEnabled = false;
    }
    else
    {
        // 【プレイモード】
        // プレイヤー視点のカメラ（FPS視点）を設定
        float aspectRatio = static_cast<float>(size.right) / static_cast<float>(size.bottom);

        proj = DirectX::XMMatrixPerspectiveFovLH(DirectX::XMConvertToRadians(CAMERA_FOV_DEGREES), aspectRatio,
                                                 CAMERA_NEAR_Z, CAMERA_FAR_Z);
        mainView = m_player->GetCamera()->GetViewMatrix();
        cameraPos = m_player->GetCamera()->GetPosition();

        // プレイヤーカメラのFog設定をGameContextへ反映
        if (auto* cam = m_player->GetCamera())
        {
            gameContext.fogEnabled = cam->IsFogEnabled();
            gameContext.fogColor = cam->GetFogColor();
            gameContext.fogStart = cam->GetFogStart();
            gameContext.fogEnd = cam->GetFogEnd();
        }
    }

    // フレームごとにライトデータをリセット
    LightManager::ResetLightData(gameContext, cameraPos);

    // Fog設定をライト定数バッファデータへ反映
    gameContext.currentLightData.fogColor =
        DirectX::XMFLOAT3(gameContext.fogColor.x, gameContext.fogColor.y, gameContext.fogColor.z);
    gameContext.currentLightData.fogStart = gameContext.fogStart;
    gameContext.currentLightData.fogEnd = gameContext.fogEnd;
    gameContext.currentLightData.fogEnabled = gameContext.fogEnabled ? 1 : 0;

    // マップ上に配置されている動的オブジェクトのライトを収集
    if (m_stage)
    {
        for (const auto& obj : m_stage->m_dynamicObjects)
        {
            if (!obj || obj->GetParent() != nullptr)
                continue;

            LightManager::CollectLightsFromObject(obj.get(), gameContext);
        }
    }

    // プレイヤーが持っているライトを収集
    if (m_player)
    {
        LightManager::CollectLightsFromObject(m_player.get(), gameContext);
    }

    // 3. 敵キャラクターが持つライトを個別に収集
    for (auto& enemy : m_enemies)
    {
        if (auto* lightComp = enemy->GetComponent<LightComponent>())
        {
            if (lightComp->enabled && gameContext.currentLightData.activeLightCount < MAX_LIGHTS)
            {
                int idx = gameContext.currentLightData.activeLightCount;

                // 敵の頭上付近にライトを配置する
                const auto ePos = enemy->GetWorldPosition();
                DirectX::XMFLOAT3 enemyLightPos = {ePos.x, ePos.y + ENEMY_LIGHT_HEIGHT_OFFSET, ePos.z};

                gameContext.currentLightData.localLights[idx].pos = enemyLightPos;
                gameContext.currentLightData.localLights[idx].range = lightComp->range;
                gameContext.currentLightData.localLights[idx].color = lightComp->color;
                gameContext.currentLightData.localLights[idx].intensity = lightComp->intensity;
                gameContext.currentLightData.localLights[idx].type = static_cast<int>(lightComp->type);

                gameContext.currentLightData.activeLightCount++;
            }
        }

        for (const auto& child : enemy->GetChildren())
        {
            LightManager::CollectLightsFromObject(child.get(), gameContext);
        }
    }

    // カリングを無効化し、デフォルトの深度ステンシル状態をセット
    context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);
    context->RSSetState(gameContext.commonStates.CullNone());

    int floorIdx = m_stage->GetFloorIndex(cameraPos.y);

    // 背景構造物とオブジェクトの描画
    m_stage->RenderWalls(gameContext, lightPos, lightColor, lightRange, cameraPos, mainView, proj);
    m_stage->RenderFloors(m_floor.get(), gameContext, lightPos, lightColor, lightRange, cameraPos, mainView, proj);
    m_stage->RenderCeilings(m_ceiling.get(), gameContext, lightPos, lightColor, lightRange, cameraPos, mainView, proj);
    m_stage->RenderObjects(gameContext, lightPos, lightColor, lightRange, cameraPos, mainView, proj, m_showHitboxes);

    // エディタカメラまたはF3キーでトグルされた場合にヒットボックを可視化
    if (m_showHitboxes || gameContext.hasOverrideCamera)
    {
        CollisionRenderer::Draw(gameContext, mainView, proj, m_stage->m_dynamicObjects);
    }

    // 壁などで使用した水滴マスク用シェーダーリソースのバインドを解除
    ID3D11ShaderResourceView* nullSRV = nullptr;
    context->PSSetShaderResources(DRIP_MAP_SLOT, 1, &nullSRV);

    // 敵キャラクターの描画
    constexpr float renderDistSq = ENEMY_RENDER_DISTANCE * ENEMY_RENDER_DISTANCE;
    for (auto& enemy : m_enemies)
    {
        DirectX::XMFLOAT3 ePos = enemy->GetWorldPosition();

        // 描画しない条件
        // 階層が大きく離れている
        if (std::abs(m_stage->GetFloorIndex(ePos.y) - floorIdx) > ACTIVE_FLOOR_RANGE)
            continue;

        // カメラからの直線距離が描画範囲外
        float dx = ePos.x - cameraPos.x, dz = ePos.z - cameraPos.z;
        if (dx * dx + dz * dz > renderDistSq)
            continue;

        // カメラの背後にいる
        DirectX::XMVECTOR ePosVec = DirectX::XMVectorSet(ePos.x, ePos.y, ePos.z, 1.0f);
        if (DirectX::XMVectorGetZ(DirectX::XMVector4Transform(ePosVec, mainView)) < BEHIND_CAMERA_CULL_Z)
            continue;

        enemy->Render(gameContext, mainView, proj, m_showHitboxes);
    }

    // プレイヤーキャラクタの描画
    m_player->Render(gameContext, mainView, proj, m_showHitboxes);

    // エディタカメラ（Scene View）時はゲーム用UI・オーバーレイを描画しない
    if (gameContext.hasOverrideCamera)
    {
        return;
    }

    // エレベーター操作プロンプトの描画（HUDや設定画面より背面に出す）
    if (m_canInteractElevator && !m_isSettingsOpen)
    {
        m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, gameContext.commonStates.NonPremultiplied());

        DirectX::SimpleMath::Viewport vp(0.0f, 0.0f, static_cast<float>(size.right - size.left),
                                         static_cast<float>(size.bottom - size.top));

        // 3D空間にあるボタンの座標を、2D画面上のピクセル座標に変換する
        DirectX::SimpleMath::Vector3 buttonPos = m_stage->GetElevator()->GetButtonWorldPosition();
        DirectX::SimpleMath::Vector3 screenPos =
            vp.Project(buttonPos, proj, mainView, DirectX::SimpleMath::Matrix::Identity);

        // ボタンの少し上に文字を描画するための矩形を計算
        float tx = screenPos.x;
        float ty = screenPos.y - POPUP_TEXT_OFFSET_Y;
        RECT textRect = {(LONG)(tx - POPUP_TEXT_HALF_WIDTH), (LONG)(ty - POPUP_TEXT_HALF_HEIGHT),
                         (LONG)(tx + POPUP_TEXT_HALF_WIDTH), (LONG)(ty + POPUP_TEXT_HALF_HEIGHT)};

        m_textRenderer->DrawStringInRect(m_spriteBatch.get(), L"[F] Exit", textRect, POPUP_TEXT_COLOR,
                                         TextAlignment::Center, POPUP_TEXT_SCALE);

        m_spriteBatch->End();
    }

    // チュートリアルテキストの収集と描画（UIManager側でSpriteBatchを開始・終了するためBeginの外で呼ぶ）
    if (m_stage && m_player && !m_isSettingsOpen)
    {
        m_activeTutorialTexts.clear();
        DirectX::XMFLOAT3 playerPos = m_player->GetWorldPosition();

        auto collectTutorialTexts = [&](auto&& self, GameObject* obj) -> void
        {
            if (!obj)
                return;

            if (auto* textComp = obj->GetComponent<TutorialTextComponent>())
            {
                const auto objPos = obj->GetWorldPosition();
                float dx = std::abs(objPos.x - playerPos.x);
                float dy = std::abs(objPos.y - playerPos.y);
                float dz = std::abs(objPos.z - playerPos.z);

                DirectX::SimpleMath::Vector3 extents = textComp->GetTriggerExtents();
                if (dx <= extents.x && dy <= extents.y && dz <= extents.z)
                {
                    m_activeTutorialTexts.push_back(textComp);
                }
            }

            for (const auto& child : obj->GetChildren())
            {
                self(self, child.get());
            }
        };

        for (const auto& obj : m_stage->m_dynamicObjects)
        {
            if (!obj || obj->GetParent() != nullptr)
                continue;

            collectTutorialTexts(collectTutorialTexts, obj.get());
        }

        m_uiManager->RenderTutorialTexts(gameContext, m_textRenderer.get(), m_activeTutorialTexts);
    }

    // 3Dワールド／プレイヤーの深度値がUIへ干渉しないようクリアし、深度ステートを戻す
    if (auto* dsv = gameContext.deviceResources.GetDepthStencilView())
    {
        context->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    }
    context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);

    // 体力・ミニマップ・心電図などのUIを描画
    m_uiManager->Render(gameContext, mainView, proj);

    // 設定画面展開中は、ゲーム画面の上にオーバーレイとして設定UIを描画
    if (m_isSettingsOpen)
    {
        m_settingsUI->Draw(gameContext, m_textRenderer.get(), true);
    }

    // 画面フェード処理（最前面に描画）
    float fadeAlpha = m_stage->GetElevator() ? m_stage->GetElevator()->GetFadeAlpha() : 0.0f;
    if (fadeAlpha > 0.0f)
    {
        m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, gameContext.commonStates.NonPremultiplied());
        RECT rect = {0, 0, size.right - size.left, size.bottom - size.top};
        m_spriteBatch->Draw(m_whiteTexture.Get(), rect, DirectX::SimpleMath::Color(0.f, 0.f, 0.f, fadeAlpha));
        m_spriteBatch->End();
    }
}

/**
 * @brief レイキャストによるオブジェクト検出処理
 *
 * @param origin レイの始点
 * @param dir レイの方向
 * @param outDist 最も近いヒット地点までの距離
 * @param outName ヒットしたオブジェクトの名前
 * @param outPos ヒットしたオブジェクトの位置
 *
 * @return 何かにヒットした場合は true
 */
bool GameManager::Raycast(const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& dir, float& outDist,
                          std::string& outName, DirectX::XMFLOAT3& outPos)
{
    DirectX::XMVECTOR origVec = DirectX::XMLoadFloat3(&origin);
    DirectX::XMVECTOR dirVec = DirectX::XMLoadFloat3(&dir);

    float closestDist = FLT_MAX; // 最も近いヒット距離を保持
    bool hasHit = false;

    // 1. 動的オブジェクトのコライダーとの交差判定
    if (m_stage)
    {
        auto raycastRecursive = [&](auto&& self, GameObject* obj) -> void
        {
            if (!obj)
                return;

            const auto worldMat = obj->GetWorldMatrix();

            for (const auto& comp : obj->GetAllComponents())
            {
                if (auto* collider = dynamic_cast<SphereColliderComponent*>(comp.get()))
                {
                    if (!collider->enabled)
                        continue;

                    float dist = 0.0f;
                    DirectX::BoundingSphere sphere = collider->GetWorldSphere(worldMat);

                    // レイが球に当たり、かつこれまでのヒット対象より手前にあるなら情報を更新
                    if (sphere.Intersects(origVec, dirVec, dist) && dist < closestDist)
                    {
                        closestDist = dist;
                        outName = obj->GetName();
                        outPos = sphere.Center;
                        hasHit = true;
                    }
                }
                else if (auto* boxCollider = dynamic_cast<BoxColliderComponent*>(comp.get()))
                {
                    if (!boxCollider->enabled)
                        continue;

                    float dist = 0.0f;
                    DirectX::BoundingOrientedBox obb = boxCollider->GetWorldOBB(worldMat);

                    if (obb.Intersects(origVec, dirVec, dist) && dist < closestDist)
                    {
                        closestDist = dist;
                        outName = obj->GetName();
                        outPos = obb.Center;
                        hasHit = true;
                    }
                }
            }

            for (const auto& child : obj->GetChildren())
            {
                self(self, child.get());
            }
        };

        for (const auto& obj : m_stage->m_dynamicObjects)
        {
            if (!obj || obj->GetParent() != nullptr)
                continue;

            raycastRecursive(raycastRecursive, obj.get());
        }
    }

    // 2. 敵キャラクターに対する交差判定
    for (const auto& enemy : m_enemies)
    {
        DirectX::XMFLOAT3 enemyPos = enemy->GetWorldPosition();
        DirectX::BoundingSphere enemySphere(enemyPos, ENEMY_PICK_RADIUS);
        float dist = 0.0f;

        if (enemySphere.Intersects(origVec, dirVec, dist) && dist < closestDist)
        {
            closestDist = dist;
            outName = "Enemy";
            outPos = enemyPos;
            hasHit = true;
        }
    }

    if (hasHit)
        outDist = closestDist;

    return hasHit;
}

/**
 * @brief 空のゲームオブジェクトをシーンに新規作成する
 */
void GameManager::CreateEmptyObject()
{
    if (!m_stage)
        return;

    // 連番を用いてユニークな名前を生成
    static int newObjectCount = 0;
    std::string newName = "New Object" + std::to_string(newObjectCount++);

    auto newObj = std::make_unique<GameObject>(newName);
    newObj->SetName(newName);

    // スポーン位置の計算
    DirectX::XMFLOAT3 spawnPos = {0.0f, 0.0f, 0.0f};
    if (m_player)
    {
        spawnPos = m_player->GetWorldPosition();
        spawnPos.y += EMPTY_OBJECT_SPAWN_HEIGHT;
        spawnPos.z += EMPTY_OBJECT_SPAWN_FORWARD;
    }

    newObj->SetPosition(spawnPos);
    m_stage->m_dynamicObjects.push_back(std::move(newObj));
}

/**
 * @brief 指定したプレハブをシーン内にスポーンさせる
 *
 * @param prefabName スポーンさせるプレハブ名
 */
void GameManager::SpawnPrefabInScene(const std::string& prefabName)
{
    if (!m_stage || !m_currentGameContext)
        return;

    DirectX::XMFLOAT3 spawnPos = {0.0f, 0.0f, 0.0f};
    float playerYaw = 0.0f;

    // プレイヤーの視線を基準に、目の上にスポーン位置を計算
    if (m_player)
    {
        spawnPos = m_player->GetWorldPosition();
        DirectX::XMFLOAT3 fwd = m_player->GetCamera()->GetForward();

        spawnPos.x += fwd.x * PREFAB_SPAWN_DISTANCE;
        spawnPos.z += fwd.z * PREFAB_SPAWN_DISTANCE;
        spawnPos.y += PREFAB_SPAWN_HEIGHT;

        playerYaw = m_player->GetCamera()->GetYaw();
    }

    // プレハブのインスタンスを生成し、向きをプレイヤーの視点方向に合わせて登録
    if (auto prefab = PrefabManager::GetInstance().Instantiate(*m_currentGameContext, prefabName, spawnPos))
    {
        DirectX::SimpleMath::Vector3 rot = prefab->GetRotation();
        rot.y = playerYaw;
        prefab->SetRotation(rot);
        m_stage->m_dynamicObjects.push_back(std::move(prefab));
    }
}

bool GameManager::ReparentObject(GameObject* child, GameObject* newParent, bool keepWorldTransform)
{
    if (!child || !m_stage)
        return false;

    if (child == newParent || child == m_player.get())
        return false;

    for (const auto& enemy : m_enemies)
    {
        if (enemy.get() == child)
            return false;
    }

    auto& objs = m_stage->m_dynamicObjects;

    if (!newParent)
    {
        if (!child->GetParent())
            return false;

        std::shared_ptr<GameObject> self = child->DetachFromParent(keepWorldTransform);
        if (!self)
            return false;

        auto it = std::find_if(objs.begin(), objs.end(),
                               [&self](const std::shared_ptr<GameObject>& p) { return p.get() == self.get(); });
        if (it == objs.end())
        {
            objs.push_back(std::move(self));
        }
        return true;
    }

    if (child->GetParent() == newParent)
        return false;

    for (GameObject* p = newParent; p != nullptr; p = p->GetParent())
    {
        if (p == child)
            return false;
    }

    auto rootIt = std::find_if(objs.begin(), objs.end(),
                               [child](const std::shared_ptr<GameObject>& p) { return p.get() == child; });
    const bool isRootDynamic = (rootIt != objs.end());

    if (!isRootDynamic && !child->GetParent())
        return false;

    std::shared_ptr<GameObject> childShared;
    if (isRootDynamic)
    {
        childShared = *rootIt;
    }
    else
    {
        childShared = child->weak_from_this().lock();
        if (!childShared)
        {
            if (GameObject* oldParent = child->GetParent())
            {
                for (const auto& sibling : oldParent->GetChildren())
                {
                    if (sibling.get() == child)
                    {
                        childShared = sibling;
                        break;
                    }
                }
            }
        }
    }

    if (!childShared)
        return false;

    if (isRootDynamic)
    {
        objs.erase(rootIt);
    }

    newParent->AddChild(childShared, keepWorldTransform);
    return true;
}

/**
 * @brief プレイヤーが死亡しているかを取得する
 *
 * @return 死亡している場合は true
 */
bool GameManager::GetIsPlayerDead() const
{
    return m_player ? m_player->GetIsDead() : false;
}

/**
 * @brief プレイヤーが脱出したかを取得する
 *
 * @return 脱出済みの場合は true
 */
bool GameManager::GetIsPlayerEscaped() const
{
    return m_isPlayerEscaped;
}

/**
 * @brief リザルト画面用データの準備を行う
 */
void GameManager::PrepareResultData()
{
    // クリア時に持っていたアイテム情報をスタティック変数に退避して、次シーンへ引き継ぐ
    if (m_player)
    {
        s_carriedItems = m_player->GetInventory().GetItems();
    }
}

/**
 * @brief ヒエラルキーに表示するオブジェクト情報リストを取得する
 *
 * @return オブジェクト情報のベクター
 */
std::vector<SelectedObjectInfo> GameManager::GetHierarchyObjects()
{
    std::vector<SelectedObjectInfo> result;

    // GUI上で値が変更されたときに即座に設定ファイルへ保存するコールバック
    auto onSave = [this]() { SaveMapConfig(); };

    // GUI上でオブジェクトが削除されたときのコールバック処理
    auto onDelete = [this](GameObject* targetObj)
    {
        if (!targetObj)
            return;

        if (!targetObj->GetParent() && m_stage)
        {
            // 親を持たないルートオブジェクトなら、ステージの管理リストから除外して破棄
            auto& objs = m_stage->m_dynamicObjects;
            objs.erase(std::remove_if(objs.begin(), objs.end(), [targetObj](const std::shared_ptr<GameObject>& p)
                                      { return p.get() == targetObj; }),
                       objs.end());
        }
        else
        {
            // 親を持つ子オブジェクトなら、親とのリンクを切断する
            targetObj->DetachFromParent();
        }
        SaveMapConfig(); // 削除後も状態を保存
    };

    // プレイヤーの情報をヒエラルキー情報に追加
    if (m_player)
    {
        EditorObjectUtils::AddObjectToHierarchy(
            m_player.get(), result, [this]() { SaveCurrentPlayerStart(); }, nullptr);
    }

    // 全ての敵の情報をヒエラルキー情報に追加
    for (size_t i = 0; i < m_enemies.size(); ++i)
    {
        EditorObjectUtils::AddObjectToHierarchy(
            m_enemies[i].get(), result, [this, i]() { SaveEnemyStart(i); }, nullptr);
    }

    // 全ての動的オブジェクトをヒエラルキー情報に追加
    if (m_stage)
    {
        for (const auto& objPtr : m_stage->m_dynamicObjects)
        {
            if (!objPtr || objPtr->GetParent() != nullptr)
                continue;

            EditorObjectUtils::AddObjectToHierarchy(objPtr.get(), result, onSave, onDelete);
        }
    }

    return result;
}

/**
 * @brief プレイヤーの現在位置を開始位置として保存する
 */
void GameManager::SaveCurrentPlayerStart()
{
    if (m_player)
    {
        MapManager::GetInstance().UpdatePlayerStart(m_player->GetWorldPosition());
    }
    SaveMapConfig(); // 位置更新後にファイルへ書き出す
}

/**
 * @brief 指定した敵の現在位置を開始位置として保存
 *
 * @param index 敵のインデックス
 */
void GameManager::SaveEnemyStart(size_t index)
{
    if (index < m_enemies.size())
    {
        MapManager::GetInstance().UpdateEnemyStart(index, m_enemies[index]->GetWorldPosition());
    }
    SaveMapConfig();
}

/**
 * @brief 現在のシーン状態をマップ設定ファイルへ保存する
 */
void GameManager::SaveMapConfig()
{
    if (m_stage)
    {
        std::vector<MapData::PrefabSpawnInfo> prefabs;
        prefabs.reserve(m_stage->m_dynamicObjects.size());
        for (const auto& obj : m_stage->m_dynamicObjects)
        {
            if (!obj || obj->GetParent() != nullptr)
                continue;

            // 自動生成アイテムなど、マップ設定に保存しないオブジェクトを除外
            if (obj->IsExcludedFromSave()) // ← GameObject側にフラグを追加する場合
                continue;

            MapData::PrefabSpawnInfo prefabInfo;
            prefabInfo.name = obj->GetPrefabName().empty() ? obj->GetName() : obj->GetPrefabName();

            auto pos = obj->GetPosition();
            prefabInfo.position = {pos.x, pos.y, pos.z};

            auto rot = obj->GetRotation();
            prefabInfo.rotation = {rot.x, rot.y, rot.z};

            nlohmann::json comps = nlohmann::json::array();
            for (const auto& comp : obj->GetAllComponents())
            {
                nlohmann::json cJson = comp->SaveToJson();
                if (!cJson.empty())
                {
                    comps.push_back(std::move(cJson));
                }
            }
            prefabInfo.componentOverrides = std::move(comps);

            nlohmann::json children = nlohmann::json::array();
            for (const auto& child : obj->GetChildren())
            {
                if (child && !child->IsExcludedFromSave())
                {
                    children.push_back(child->SerializeToJson());
                }
            }
            prefabInfo.children = std::move(children);

            prefabs.push_back(std::move(prefabInfo));
        }
        MapManager::GetInstance().UpdatePrefabs(prefabs);
    }

    if (m_player)
    {
        MapManager::GetInstance().UpdatePlayerStart(m_player->GetWorldPosition());
    }
    for (size_t i = 0; i < m_enemies.size(); ++i)
    {
        MapManager::GetInstance().UpdateEnemyStart(i, m_enemies[i]->GetWorldPosition());
    }

    MapManager::GetInstance().SaveMapConfig(m_currentMapPath);
}