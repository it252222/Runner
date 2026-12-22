#include "pch.h"
#include "Player.h"
#include <cmath>
#include <cstdlib>
#include <cfloat>
#include <algorithm>
#include "InputManager.h"
#include "../../../../AudioManager.h"
#include "../GameEngine/EditorSelection.h"
#include "../GameManager.h"
#include "Scene/GameScene/Game/GameComponents.h"
#include "../GameEngine/Engine/Physics/PhysicsSystem.h"

Player::Player()
    : GameObject("Player"), m_velocity(0, 0, 0), m_radius(0.4f), m_height(1.6f), m_interactTargetPos(0.0f, 0.0f, 0.0f),
      m_stamina(MAX_STAMINA), m_isDashing(false), m_isExhausted(false)
{
    SetPosition(DirectX::SimpleMath::Vector3(0, 0, 0));

    // プレイヤーの移動用球コライダーを追加
    auto* col = AddComponent<SphereColliderComponent>();
    col->offset = DirectX::XMFLOAT3(0.0f, m_radius, 0.0f);
    col->radius = m_radius;

    // プレイヤーの物理演算用リジッドボディを追加
    auto* rb = AddComponent<RigidBodyComponent>();
    rb->useGravity = true;
    rb->isKinematic = false;
    rb->gravityScale = GRAVITY / 15.0f;
    rb->drag = 0.0f;

    // プレイヤー自身に懐中電灯用のスポットライトコンポーネントを標準装備
    auto* light = AddComponent<LightComponent>();
    if (light)
    {
        light->enabled = true;
        light->type = LightComponent::LightType::Spot;
        light->color = {1.0f, 0.95f, 0.8f};
        light->intensity = 3.0f;
        light->range = 20.0f;
    }
}

Player::~Player()
{
    while (ShowCursor(TRUE) < 0)
        ;
}

/**
 * @brief プレイヤーの初期化を行う
 *
 * @param gameContext ゲーム全体の共有データ
 * @param startPos 初期スポーン位置
 * @param startYaw 初期を向く水平角度
 */
void Player::Initialize(GameContext& gameContext, DirectX::XMFLOAT3 startPos, float startYaw)
{
    SetPosition(startPos);
    SetRotation(DirectX::SimpleMath::Vector3(0.0f, DirectX::XMConvertToRadians(startYaw), 0.0f));

    // カメラの初期化
    m_camera = std::make_unique<Camera>();
    m_camera->Initialize(startPos, DirectX::XMConvertToRadians(startYaw));

    // インベントリの初期化
    m_inventory.Initialize(gameContext);
    m_inventory.AutoAddItem(std::make_shared<FuseItem>());

    // 画面エフェクトマネージャーの初期化
    m_effectManager = std::make_unique<EffectManager>();
    m_effectManager->Initialize(gameContext.deviceResources.GetD3DDevice(),
                                gameContext.deviceResources.GetD3DDeviceContext());

    // 3人称視点用プレイヤーアニメーターの初期化
    m_animator.Initialize(gameContext.deviceResources.GetD3DDevice(),
                          gameContext.deviceResources.GetD3DDeviceContext());

    m_hasPrevMouse = false;
}

/**
 * @brief プレイヤーの毎フレームの更新処を行う
 *
 * @param gameContext ゲーム全体の共有データ
 * @param stage 現在のステージ情報
 */
void Player::Update(GameContext& gameContext, const Stage* stage)
{
    float dt = static_cast<float>(gameContext.timer.GetElapsedSeconds());
    DirectX::SimpleMath::Vector3 currentPos = GetPosition();

    // 死亡中の処理
    if (m_isDying)
    {
        m_deathTimer += dt;
        m_camera->UpdateJumpScare(dt, currentPos, m_height, m_enemyFacePos, m_deathTimer, JUMP_SCARE_DURATION);

        DirectX::SimpleMath::Vector3 rot = GetRotation();
        rot.y = m_camera->GetYaw();
        SetRotation(rot);

        if (m_effectManager)
            m_effectManager->Update(gameContext);

        if (m_camera->GetIsThirdPerson())
            m_animator.Update(dt);

        for (auto& child : m_children)
        {
            child->Update(dt, stage);
        }

        if (m_deathTimer > JUMP_SCARE_DURATION)
        {
            m_isDead = true;
        }
        return;
    }

    auto& input = InputManager::GetInstance();
    auto mouseState = input.GetMouseState();
    HWND hwnd = gameContext.deviceResources.GetWindow();

    if (!m_hasPrevMouse)
    {
        m_prevMouseX = mouseState.x;
        m_prevMouseY = mouseState.y;
        m_hasPrevMouse = true;
    }

    // インベントリの開閉トグル処理
    bool justClosed = false;
    if (input.GetActionDown("Inventory"))
    {
        m_isInventoryOpen = !m_isInventoryOpen;
        if (!m_isInventoryOpen)
            justClosed = true;
    }

    float mouseDx = 0.0f;
    float mouseDy = 0.0f;

#ifdef _DEBUG
    // デバッグビルド時のマウスカーソル制御
    if (GetForegroundWindow() == hwnd)
    {
        if (m_isInventoryOpen || input.GetActionDown("Menu"))
        {
            while (ShowCursor(TRUE) < 0)
                ;
            if (m_isInventoryOpen)
                m_inventory.Update(gameContext);
            m_prevMouseX = mouseState.x;
            m_prevMouseY = mouseState.y;
            return;
        }

        // マウスカーソルを表示する
        while (ShowCursor(TRUE) < 0)
            ;

        if (justClosed)
        {
            m_prevMouseX = mouseState.x;
            m_prevMouseY = mouseState.y;
        }
        else
        {
            if (mouseState.rightButton)
            {
                mouseDx = static_cast<float>(mouseState.x - m_prevMouseX);
                mouseDy = static_cast<float>(mouseState.y - m_prevMouseY);
            }
        }
    }
    else
    {
        while (ShowCursor(TRUE) < 0)
            ;
    }
#else
    // ビルド時のマウスカーソルロックと視点移動量計算
    if (GetForegroundWindow() == hwnd)
    {
        if (m_isInventoryOpen || input.GetActionDown("Menu"))
        {
            while (ShowCursor(TRUE) < 0)
                ;
            if (m_isInventoryOpen)
                m_inventory.Update(gameContext);
            m_prevMouseX = mouseState.x;
            m_prevMouseY = mouseState.y;
            return;
        }

        while (ShowCursor(FALSE) >= 0)
            ;

        RECT rect;
        GetClientRect(hwnd, &rect);
        POINT centerPoint = {(rect.right - rect.left) / 2, (rect.bottom - rect.top) / 2};

        POINT currentMousePos;
        GetCursorPos(&currentMousePos);
        ScreenToClient(hwnd, &currentMousePos);

        if (justClosed)
        {
            mouseDx = 0.0f;
            mouseDy = 0.0f;
        }
        else
        {
            mouseDx = static_cast<float>(currentMousePos.x - centerPoint.x);
            mouseDy = static_cast<float>(currentMousePos.y - centerPoint.y);
        }

        ClientToScreen(hwnd, &centerPoint);
        SetCursorPos(centerPoint.x, centerPoint.y);
    }
    else
    {
        while (ShowCursor(TRUE) < 0)
            ;
    }
#endif

    m_prevMouseX = mouseState.x;
    m_prevMouseY = mouseState.y;

    // ゲームパッドの右スティック入力による視点移動の加算
    const auto& padState = input.GetGamePadState();
    float padRightX = padState.thumbSticks.rightX;
    float padRightY = -padState.thumbSticks.rightY;
    if (std::abs(padRightX) > 0.1f)
        mouseDx += padRightX * 5.0f;
    if (std::abs(padRightY) > 0.1f)
        mouseDy += padRightY * 5.0f;

    // 移動方向の入力計算
    float inputX = input.GetAxis("Right");
    float inputZ = input.GetAxis("Forward");

    DirectX::SimpleMath::Vector2 inputDir(inputX, inputZ);
    bool isMoving = inputDir.LengthSquared() > 0.01f;
    if (isMoving)
        inputDir.Normalize();

    // スタミナ・ダッシュ状態の管理
    if (m_isExhausted)
    {
        m_isDashing = false;
        m_stamina += STAMINA_RECOVER_RATE * dt;
        if (m_stamina >= STAMINA_RECOVERY_THRESHOLD)
            m_isExhausted = false;
    }
    else
    {
        if (input.GetAction("Dash") && m_stamina > 0.0f && isMoving)
        {
            m_isDashing = true;
            m_stamina -= STAMINA_DECREASE_RATE * dt;
            if (m_stamina <= 0.0f)
            {
                m_stamina = 0.0f;
                m_isExhausted = true;
            }
        }
        else
        {
            m_isDashing = false;
            m_stamina += STAMINA_RECOVER_RATE * dt;
            if (m_stamina > MAX_STAMINA)
                m_stamina = MAX_STAMINA;
        }
    }

    // 移動速度と変位量の算出
    float currentSpeed = m_isDashing ? DASH_SPEED : WALK_SPEED;
    float yaw = m_camera->GetYaw();
    float s = std::sin(yaw);
    float c = std::cos(yaw);
    float localMoveX = (inputDir.x * c) + (inputDir.y * s);
    float localMoveZ = (inputDir.x * -s) + (inputDir.y * c);

    auto* collider = GetComponent<SphereColliderComponent>();
    auto* rigidBody = GetComponent<RigidBodyComponent>();

    // リジッドボディに水平移動速度を反映し、PhysicsSystemで壁・床の衝突解決を実行
    bool isGrounded = false;
    if (rigidBody)
    {
        rigidBody->velocity.x = localMoveX * currentSpeed;
        rigidBody->velocity.z = localMoveZ * currentSpeed;

        PhysicsSystem::ResolveMovement(rigidBody, collider, currentPos, dt, stage, &isGrounded);

        // 重力と床接地判定後のジャンプ入力処理
        if (isGrounded && input.GetActionDown("Jump"))
        {
            rigidBody->velocity.y = JUMP_SPEED;
        }

        m_velocity = DirectX::XMFLOAT3(rigidBody->velocity.x, rigidBody->velocity.y, rigidBody->velocity.z);
    }

    // 動的オブジェクトとの押し出し判定
    if (stage)
    {
        PhysicsSystem::ResolveDynamicCollisions<BoxColliderComponent, ItemComponent>(currentPos, m_radius, m_height,
                                                                                     stage->m_dynamicObjects);
    }

    // カメラ視点切り替えキーの入力処理
    if (input.GetActionDown("CameraToggle"))
    {
        m_camera->ToggleThirdPerson();
    }

    // カメラの更新を先に行い、最新YawをTransformへ反映
    m_camera->Update(dt, currentPos, m_height, mouseDx * 0.5f, mouseDy * 0.5f, isGrounded, isMoving, m_isDashing);

    SetPosition(currentPos);

    DirectX::SimpleMath::Vector3 rot = GetRotation();
    rot.y = m_camera->GetYaw();
    SetRotation(rot);

    // 懐中電灯ライトコンポーネントの向きをカメラの視線に合わせる
    if (auto* lightComp = GetComponent<LightComponent>())
    {
        const DirectX::XMFLOAT3 camFwd = m_camera->GetForward();
        const DirectX::SimpleMath::Matrix invWorld = GetWorldMatrix().Invert();
        DirectX::SimpleMath::Vector3 localFwd =
            DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3(camFwd), invWorld);
        if (localFwd.LengthSquared() > 1e-6f)
        {
            localFwd.Normalize();
        }
        lightComp->direction = localFwd;
    }

    // 3人称視点時のみアニメーターを更新
    if (m_camera->GetIsThirdPerson())
    {
        m_animator.Update(dt);
    }

    if (m_effectManager)
    {
        m_effectManager->Update(gameContext);
    }

    // 足音の再生管理
    if (isMoving && isGrounded)
    {
        m_wasFootstepActive = true;
        m_footstepTimer += dt;
        float currentInterval = m_isDashing ? RUN_INTERVAL : WALK_INTERVAL;

        if (m_footstepTimer >= currentInterval)
        {
            m_footstepTimer = 0.0f;
            AudioManager::GetInstance().StopSE(L"Resources/Sounds/Walk.wav");
            AudioManager::GetInstance().StopSE(L"Resources/Sounds/Run.wav");

            const wchar_t* soundPath = m_isDashing ? L"Resources/Sounds/Run.wav" : L"Resources/Sounds/Walk.wav";
            AudioManager::GetInstance().PlaySE(soundPath, 0.3f);
        }
    }
    else if (m_wasFootstepActive)
    {
        m_wasFootstepActive = false;
        m_footstepTimer = 0.0f;
        AudioManager::GetInstance().StopSE(L"Resources/Sounds/Walk.wav");
        AudioManager::GetInstance().StopSE(L"Resources/Sounds/Run.wav");
    }

    // インタラクト・アイテム検出処理
    m_canInteract = false;
    if (stage)
    {
        DirectX::XMFLOAT3 camPos = m_camera->GetPosition();
        DirectX::XMVECTOR camPosVec = DirectX::XMLoadFloat3(&camPos);
        DirectX::XMFLOAT3 fwd = m_camera->GetForward();
        DirectX::XMVECTOR fwdVec = DirectX::XMLoadFloat3(&fwd);
        float minDistance = INTERACT_DISTANCE;
        Stage* mutableStage = const_cast<Stage*>(stage);

        auto targetObjIt = mutableStage->m_dynamicObjects.end();
        ItemComponent* foundItemComp = nullptr;
        DoorComponent* foundDoorComp = nullptr;

        for (auto it = mutableStage->m_dynamicObjects.begin(); it != mutableStage->m_dynamicObjects.end(); ++it)
        {
            float hitDist = FLT_MAX;
            bool hasHit = false;
            DirectX::XMFLOAT3 hitCenter(0.0f, 0.0f, 0.0f);

            for (auto& comp : (*it)->GetAllComponents())
            {
                if (auto* sphereCol = dynamic_cast<SphereColliderComponent*>(comp.get()))
                {
                    if (sphereCol->enabled)
                    {
                        float d = 0.0f;
                        DirectX::BoundingSphere sphere = sphereCol->GetWorldSphere((*it)->GetPosition());
                        if (sphere.Intersects(camPosVec, fwdVec, d) && d < hitDist)
                        {
                            hitDist = d;
                            hasHit = true;
                            hitCenter = sphere.Center;
                        }
                    }
                }
                else if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
                {
                    if (boxCol->enabled)
                    {
                        float d = 0.0f;
                        DirectX::BoundingOrientedBox obb =
                            boxCol->GetWorldOBB((*it)->GetPosition(), (*it)->GetRotation());
                        if (obb.Intersects(camPosVec, fwdVec, d) && d < hitDist)
                        {
                            hitDist = d;
                            hasHit = true;
                            hitCenter = obb.Center;
                        }
                    }
                }
            }

            if (hasHit && hitDist < minDistance)
            {
                ItemComponent* tempItemComp = (*it)->GetComponent<ItemComponent>();
                DoorComponent* tempDoorComp = (*it)->GetComponent<DoorComponent>();

                if (tempItemComp != nullptr || tempDoorComp != nullptr)
                {
                    minDistance = hitDist;
                    m_canInteract = true;
                    m_interactTargetPos = hitCenter;
                    targetObjIt = it;

                    foundItemComp = tempItemComp;
                    foundDoorComp = tempDoorComp;
                }
            }
        }

        // インタラクトキーが押された時の処理
        if (input.GetActionDown("Interact") && m_canInteract && targetObjIt != mutableStage->m_dynamicObjects.end())
        {
            if (foundItemComp)
            {
                DirectX::SimpleMath::Vector3 itemPos = (*targetObjIt)->GetPosition();
                bool added = foundItemComp->OnPickedUp(m_inventory, m_effectManager.get(), itemPos);

                if (added)
                {
                    mutableStage->m_dynamicObjects.erase(targetObjIt);
                    m_canInteract = false;
                    foundItemComp = nullptr;
                    AudioManager::GetInstance().PlaySE(L"Resources/Sounds/ItemGet.wav");
                }
            }
            else if (foundDoorComp)
            {
                foundDoorComp->OnInteract(this);
            }
        }
    }

    // 子オブジェクトの更新を伝播
    for (auto& child : m_children)
    {
        child->Update(dt, stage);
    }
}

/**
 * @brief プレイヤー自身およびUI、エフェクトの描画を行う
 */
void Player::Render(GameContext& gameContext, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, bool showHitboxes)
{
    DirectX::SimpleMath::Vector3 currentPos = GetPosition();

    // 3人称視点の場合のみ、プレイヤー自身の3Dモデルを描画する
    if (m_camera->GetIsThirdPerson())
    {
        m_animator.Render(gameContext.deviceResources.GetD3DDeviceContext(), gameContext.commonStates, view, proj,
                          currentPos, m_camera->GetYaw(), {0, 0, 0}, {0, 0, 0}, 0.0f);
    }

    // デバッグ用球体の遅延生成
    if ((gameContext.hasOverrideCamera || showHitboxes) && !m_debugSphere)
    {
        m_debugSphere =
            DirectX::GeometricPrimitive::CreateSphere(gameContext.deviceResources.GetD3DDeviceContext(), 1.0f, 8);
    }

    // デバッグ用の位置マーカー描画
    if (gameContext.hasOverrideCamera && m_debugSphere)
    {
        auto markerWorld =
            DirectX::SimpleMath::Matrix::CreateScale(0.3f) *
            DirectX::SimpleMath::Matrix::CreateTranslation(currentPos.x, currentPos.y + m_height * 0.5f, currentPos.z);

        m_debugSphere->Draw(markerWorld, view, proj, DirectX::Colors::DeepSkyBlue);
    }

    bool isSelected = false;
    if (gameContext.hasOverrideCamera)
    {
        const auto& sel = EditorSelection::GetInstance().GetSelectedObject();
        if (sel.has_value() && sel->name == "Player")
            isSelected = true;
    }

    // エディタ選択時のコライダー表示
    if (gameContext.hasOverrideCamera && isSelected && m_debugSphere)
    {
        if (auto* collider = GetComponent<SphereColliderComponent>())
        {
            auto sphere = collider->GetWorldSphere(currentPos);
            auto colliderWorld = DirectX::SimpleMath::Matrix::CreateScale(sphere.Radius * 2.0f) *
                                 DirectX::SimpleMath::Matrix::CreateTranslation(sphere.Center);

            m_debugSphere->Draw(colliderWorld, view, proj, DirectX::Colors::LimeGreen, nullptr, true);
        }
    }

    if (m_effectManager)
    {
        m_effectManager->Render(gameContext, view, proj, m_camera->GetPosition());
    }

    if (m_isInventoryOpen)
    {
        m_inventory.Draw(gameContext);
    }

    // ヒットボックス表示フラグが有効な場合のデバッグ描画
    if (showHitboxes && m_debugSphere)
    {
        if (auto* collider = GetComponent<SphereColliderComponent>())
        {
            auto sphere = collider->GetWorldSphere(currentPos);
            auto debugWorld = DirectX::SimpleMath::Matrix::CreateScale(sphere.Radius * 2.0f) *
                              DirectX::SimpleMath::Matrix::CreateTranslation(sphere.Center);

            m_debugSphere->Draw(debugWorld, view, proj, DirectX::Colors::LimeGreen, nullptr, true);
        }
    }

    // 子オブジェクトの描画を伝播
    DirectX::XMFLOAT3 renderCamPos =
        gameContext.hasOverrideCamera
            ? gameContext.overridePos
            : (m_camera ? m_camera->GetPosition()
                        : DirectX::XMFLOAT3(currentPos.x, currentPos.y + m_height, currentPos.z));

    for (auto& child : m_children)
    {
        child->Render(gameContext, renderCamPos, view, proj, showHitboxes);
    }
}

/**
 * @brief 敵に捕まった際のジャンプスケアを開始します。
 *
 * @param enemyFacePos 目の前に迫ってきた敵の顔の位置
 */
void Player::CatchByEnemy(DirectX::XMFLOAT3 enemyFacePos)
{
    if (!m_isDying && !m_isDead)
    {
        m_isDying = true;
        m_deathTimer = 0.0f;
        m_enemyFacePos = enemyFacePos;
        m_isInventoryOpen = false;
    }
}