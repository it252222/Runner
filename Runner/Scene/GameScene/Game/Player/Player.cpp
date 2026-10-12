#include "pch.h"
#include "Player.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include "InputManager.h"
#include "../../../../AudioManager.h"
#include "../GameEngine/EditorSelection.h"
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include "../GameEngine/Engine/Component/BoxColliderComponent.h"
#include "../GameManager.h"
#include "Scene/GameScene/Game/Component/ItemComponent.h"
#include "Scene/GameScene/Game/Component/DoorComponent.h"
#include "Scene/GameScene/Game/Component/LightComponent.h"

using namespace DirectX;

Player::Player()
    : m_position(0, 0, 0), m_velocity(0, 0, 0), m_radius(0.4f), m_height(1.6f), m_interactTargetPos(0.0f, 0.0f, 0.0f),
      m_stamina(MAX_STAMINA), m_isDashing(false), m_isExhausted(false)
{
    // デフォルトの球コライダーをコンポーネントとしてアタッチしておく
    auto* col = AddComponent<SphereColliderComponent>();
    col->offset = DirectX::XMFLOAT3(0.0f, m_radius, 0.0f);
    col->radius = m_radius;
}

Player::~Player()
{
    while (ShowCursor(TRUE) < 0)
        ;
}

/**
 * @brief プレイヤーの初期化
 *
 * @param gameContext ゲーム全体の共有データ
 * @param startPos プレイヤーの初期配置座標
 * @param startYaw プレイヤーの初期の向き（度数法）
 */
void Player::Initialize(GameContext& gameContext, DirectX::XMFLOAT3 startPos, float startYaw)
{
    m_position = startPos;

    // カメラを作成
    m_camera = std::make_unique<Camera>();
    m_camera->Initialize(startPos, DirectX::XMConvertToRadians(startYaw));

    // 松明を作成
    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);

    // インベントリの作成
    m_inventory.Initialize(gameContext);

    // テスト用にFuseをインベントリに追加
    m_inventory.AutoAddItem(std::make_shared<FuseItem>());

    // エフェクトを作成
    m_effectManager = std::make_unique<EffectManager>();
    m_effectManager->Initialize(gameContext.deviceResources.GetD3DDevice(),
                                gameContext.deviceResources.GetD3DDeviceContext());

    // プレイヤーアニメーターの初期化
    m_animator.Initialize(gameContext.deviceResources.GetD3DDevice(),
                          gameContext.deviceResources.GetD3DDeviceContext());

    auto* light = AddComponent<LightComponent>();
    light->color = DirectX::XMFLOAT3(0.9f, 0.95f, 1.0f); // Torchと同じ青白い色
    light->range = 15.0f;
    light->intensity = 1.0f;

    m_debugSphere =
        DirectX::GeometricPrimitive::CreateSphere(gameContext.deviceResources.GetD3DDeviceContext(), 1.0f, 8);
}

/**
 * @brief プレイヤーの更新
 *
 * @param gameContext ゲーム全体の共有データ
 * @param stage 当たり判定のチェックに使用するステージ情報
 */
void Player::Update(GameContext& gameContext, const Stage* stage)
{
    // デルタタイム
    float dt = float(gameContext.timer.GetElapsedSeconds());

    // 死んだ場合
    if (m_isDying)
    {
        m_deathTimer += dt;
        // カメラのジャンプスケアをつける
        m_camera->UpdateJumpScare(dt, m_position, m_height, m_enemyFacePos, m_deathTimer, JUMP_SCARE_DURATION);

        XMVECTOR torchOffset = XMVectorSet(0.3f, m_height * 0.7f, 1.0f, 0.0f);
        XMVECTOR rotatedOffset = XMVector3TransformNormal(torchOffset, XMMatrixRotationY(m_camera->GetYaw()));
        XMVECTOR playerPosVec = XMLoadFloat3(&m_position);
        XMFLOAT3 finalTorchPos;
        XMStoreFloat3(&finalTorchPos, playerPosVec + rotatedOffset);
        // 松明の更新は継続
        m_torch->SetPosition(finalTorchPos);
        m_torch->Update(gameContext);

        if (m_effectManager)
        {
            m_effectManager->Update(gameContext);
        }

        m_animator.Update(dt);

        // ジャンプスケアが終わったらこうする
        if (m_deathTimer > JUMP_SCARE_DURATION)
        {
            m_isDead = true;
        }
        return;
    }

    // キーボードマウスの入力受け
    auto state = InputManager::GetInstance().GetKeyboardState();
    auto mouseState = InputManager::GetInstance().GetMouseState();
    HWND hwnd = gameContext.deviceResources.GetWindow();

    // インベントリの処理
    bool justClosed = false;
    if (state.Tab && !m_prevTabState)
    {
        m_isInventoryOpen = !m_isInventoryOpen;
        if (!m_isInventoryOpen)
            justClosed = true;
    }
    m_prevTabState = state.Tab;

    // マウスの移動取得
    float mouseDx = 0.0f;
    float mouseDy = 0.0f;

    // 前回のマウス座標を記憶
    static int prevMouseX = mouseState.x;
    static int prevMouseY = mouseState.y;

#ifdef _DEBUG
    // ==========================================
    // Debugモード（エディタ時）のカーソル・視点操作
    // ==========================================
    if (GetForegroundWindow() == hwnd)
    {
        if (m_isInventoryOpen || state.Escape)
        {
            while (ShowCursor(TRUE) < 0)
                ;
            if (m_isInventoryOpen)
                m_inventory.Update(gameContext);
            return;
        }

        // ImGuiを触るためにカーソルは表示
        while (ShowCursor(TRUE) < 0)
            ;

        if (justClosed)
        {
            prevMouseX = mouseState.x;
            prevMouseY = mouseState.y;
        }
        else
        {
            // 右クリックを押している間だけ視点を動かす
            if (mouseState.rightButton)
            {
                mouseDx = float(mouseState.x - prevMouseX);
                mouseDy = float(mouseState.y - prevMouseY);
            }
        }
    }
    else
    {
        while (ShowCursor(TRUE) < 0)
            ;
    }
#else
    // Releaseモードカーソル・視点操作
    if (GetForegroundWindow() == hwnd)
    {
        if (m_isInventoryOpen || state.Escape)
        {
            while (ShowCursor(TRUE) < 0)
                ;
            if (m_isInventoryOpen)
                m_inventory.Update(gameContext);
            return;
        }

        // ゲーム中はカーソルを非表示にする
        while (ShowCursor(FALSE) >= 0)
            ;

        // ウィンドウの中心座標をスクリーン座標で取得
        RECT rect;
        GetClientRect(hwnd, &rect);
        POINT centerPoint = {(rect.right - rect.left) / 2, (rect.bottom - rect.top) / 2};

        // 比較用に現在のマウスのウィンドウ内ローカル座標を求める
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
            // 「現在のマウス位置」と「ウィンドウの中心」のズレを移動量(dx, dy)とする
            mouseDx = static_cast<float>(currentMousePos.x - centerPoint.x);
            mouseDy = static_cast<float>(currentMousePos.y - centerPoint.y);
        }

        // マウスカーソルを強制的にウィンドウの中心に戻す
        ClientToScreen(hwnd, &centerPoint);
        SetCursorPos(centerPoint.x, centerPoint.y);
    }
    else
    {
        while (ShowCursor(TRUE) < 0)
            ;
    }
#endif

    // 次のフレームのために現在の座標を保存
    prevMouseX = mouseState.x;
    prevMouseY = mouseState.y;

    // 移動処理
    float inputX = 0.0f;
    float inputZ = 0.0f;
    if (state.W)
    {
        inputZ += 1.0f;
    }
    if (state.S)
    {
        inputZ -= 1.0f;
    }
    if (state.A)
    {
        inputX -= 1.0f;
    }
    if (state.D)
    {
        inputX += 1.0f;
    }

    DirectX::SimpleMath::Vector2 inputDir(inputX, inputZ);
    bool isMoving = inputDir.LengthSquared() > 0.0f;
    if (isMoving)
        inputDir.Normalize();

    // スタミナが切れてるかどうか
    if (m_isExhausted)
    {
        m_isDashing = false;
        m_stamina += STAMINA_RECOVER_RATE * dt;
        if (m_stamina >= STAMINA_RECOVERY_THRESHOLD)
            m_isExhausted = false;
    }
    else
    {
        // ダッシュ処理
        if (state.LeftShift && m_stamina > 0.0f && isMoving)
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

    // 実際の移動
    float currentSpeed = m_isDashing ? DASH_SPEED : WALK_SPEED;
    float s = sin(m_camera->GetYaw());
    float c = cos(m_camera->GetYaw());
    float localMoveX = (inputDir.x * c) + (inputDir.y * s);
    float localMoveZ = (inputDir.x * -s) + (inputDir.y * c);
    float finalMoveX = localMoveX * currentSpeed * dt;
    float finalMoveZ = localMoveZ * currentSpeed * dt;

    // 球コライダーコンポーネント経由で当たり判定を行う（ステージの壁）
    auto* collider = GetComponent<SphereColliderComponent>();

    m_position.x += finalMoveX;
    if (collider && collider->enabled)
    {
        auto sphereX = collider->GetWorldSphere(m_position);
        if (stage->CheckWallCollision(sphereX))
            m_position.x -= finalMoveX;
    }

    m_position.z += finalMoveZ;
    if (collider && collider->enabled)
    {
        auto sphereZ = collider->GetWorldSphere(m_position);
        if (stage->CheckWallCollision(sphereZ))
            m_position.z -= finalMoveZ;
    }

    // ★追加: 動的オブジェクト（BoxCollider / SphereCollider）とのめり込み押し出し処理
    // プレイヤーの高さ(m_height)を考慮したカプセル状の判定に変更
    for (const auto& obj : stage->m_dynamicObjects)
    {
        for (auto& comp : obj->GetAllComponents())
        {
            // BoxColliderComponent との押し出し
            if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
            {
                if (boxCol->enabled)
                {
                    DirectX::BoundingOrientedBox obb = boxCol->GetWorldOBB(obj->GetPosition(), obj->GetRotation());
                    float playerRadius = m_radius;

                    // プレイヤーの座標をOBBのローカル空間に変換
                    DirectX::XMVECTOR playerPosVec = DirectX::XMLoadFloat3(&m_position);
                    DirectX::XMVECTOR boxCenter = DirectX::XMLoadFloat3(&obb.Center);
                    DirectX::XMVECTOR quat = DirectX::XMLoadFloat4(&obb.Orientation);
                    DirectX::XMVECTOR invQuat = DirectX::XMQuaternionInverse(quat);

                    DirectX::XMVECTOR diff = DirectX::XMVectorSubtract(playerPosVec, boxCenter);
                    DirectX::XMVECTOR localPos = DirectX::XMVector3Rotate(diff, invQuat);
                    DirectX::XMFLOAT3 localPosF;
                    DirectX::XMStoreFloat3(&localPosF, localPos);

                    // ローカルY軸で最も近い点にクランプ
                    float closestLocalY = std::max(localPosF.y, std::min(0.0f, localPosF.y + m_height));
                    localPosF.y = closestLocalY;

                    // ローカル空間の AABB に対して最近傍点を計算
                    float closestX = std::max(-obb.Extents.x, std::min(localPosF.x, obb.Extents.x));
                    float closestY = std::max(-obb.Extents.y, std::min(localPosF.y, obb.Extents.y));
                    float closestZ = std::max(-obb.Extents.z, std::min(localPosF.z, obb.Extents.z));

                    DirectX::XMVECTOR localClosestPoint = DirectX::XMVectorSet(closestX, closestY, closestZ, 0.0f);

                    // クランプしたプレイヤー座標と最近傍点の距離を計算
                    DirectX::XMVECTOR clampedLocalPlayerPos = DirectX::XMLoadFloat3(&localPosF);
                    DirectX::XMVECTOR localToClosest =
                        DirectX::XMVectorSubtract(clampedLocalPlayerPos, localClosestPoint);
                    float distanceSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(localToClosest));

                    if (distanceSq < playerRadius * playerRadius)
                    {
                        float distance = std::sqrt(distanceSq);
                        float pushDist = playerRadius - distance;

                        DirectX::XMVECTOR pushDirLocal;
                        if (distance > 0.0001f)
                        {
                            pushDirLocal = DirectX::XMVectorScale(localToClosest, 1.0f / distance);
                            pushDirLocal = DirectX::XMVectorSetY(pushDirLocal, 0.0f); // XZ平面のみで押し出す
                            if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(pushDirLocal)) > 0.0001f)
                            {
                                pushDirLocal = DirectX::XMVector3Normalize(pushDirLocal);
                            }
                        }
                        else
                        {
                            pushDirLocal = DirectX::XMVectorSet(0.0f, 0.0f, -1.0f, 0.0f);
                        }

                        // 押し出しベクトルをワールド空間の回転に戻して適用
                        DirectX::XMVECTOR pushDirWorld = DirectX::XMVector3Rotate(pushDirLocal, quat);

                        DirectX::XMVECTOR actualPos = DirectX::XMLoadFloat3(&m_position);
                        actualPos = DirectX::XMVectorAdd(actualPos, DirectX::XMVectorScale(pushDirWorld, pushDist));
                        DirectX::XMStoreFloat3(&m_position, actualPos);
                    }
                }
            }
            // SphereColliderComponent との押し出し
            else if (auto* sphereCol = dynamic_cast<SphereColliderComponent*>(comp.get()))
            {
                if (sphereCol->enabled)
                {
                    DirectX::BoundingSphere objSphere = sphereCol->GetWorldSphere(obj->GetPosition());
                    DirectX::XMFLOAT3 currentPos = m_position;
                    float playerRadius = m_radius;

                    DirectX::XMVECTOR objCenterVec = DirectX::XMLoadFloat3(&objSphere.Center);
                    DirectX::XMVECTOR playerVec = DirectX::XMLoadFloat3(&currentPos);

                    DirectX::XMVECTOR diff = DirectX::XMVectorSubtract(playerVec, objCenterVec);
                    float distanceSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(diff));
                    float totalRadius = playerRadius + objSphere.Radius;

                    if (distanceSq < totalRadius * totalRadius)
                    {
                        float distance = std::sqrt(distanceSq);
                        float pushDist = totalRadius - distance;

                        DirectX::XMVECTOR pushDir;
                        if (distance > 0.0001f)
                        {
                            pushDir = DirectX::XMVectorScale(diff, 1.0f / distance);
                            pushDir = DirectX::XMVectorSetY(pushDir, 0.0f);
                            if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(pushDir)) > 0.0001f)
                            {
                                pushDir = DirectX::XMVector3Normalize(pushDir);
                            }
                        }
                        else
                        {
                            pushDir = DirectX::XMVectorSet(0.0f, 0.0f, -1.0f, 0.0f);
                        }

                        playerVec = DirectX::XMVectorAdd(playerVec, DirectX::XMVectorScale(pushDir, pushDist));
                        DirectX::XMStoreFloat3(&m_position, playerVec);
                    }
                }
            }
        }
    }

    m_velocity.y -= GRAVITY * dt;
    m_position.y += m_velocity.y * dt;

    bool isGrounded = false;

    // 平らな床や階段の斜面との当たり判定を行い、Y座標を調整する
    if (collider && collider->enabled)
    {
        auto sphereY = collider->GetWorldSphere(m_position);
        float groundY = 0.0f;

        if (stage->CheckFloorCollision(sphereY, groundY))
        {
            if (m_position.y < groundY)
            {
                m_position.y = groundY;
                m_velocity.y = 0.0f;
                isGrounded = true;
                if (state.Space)
                    m_velocity.y = JUMP_SPEED;
            }
        }
    }

    if (state.F5 && !m_prevF5)
    {
        m_camera->ToggleThirdPerson();
    }
    m_prevF5 = state.F5;

    // カメラの更新
    m_camera->Update(dt, m_position, m_height, mouseDx, mouseDy, isGrounded, isMoving, m_isDashing);

    // 松明の情報
    XMVECTOR torchOffset = XMVectorSet(0.3f, m_height * 0.7f, 1.0f, 0.0f);
    XMVECTOR rotatedOffset = XMVector3TransformNormal(torchOffset, XMMatrixRotationY(m_camera->GetYaw()));
    XMVECTOR playerPosVec = XMLoadFloat3(&m_position);
    XMFLOAT3 finalTorchPos;
    XMStoreFloat3(&finalTorchPos, playerPosVec + rotatedOffset);
    m_torch->SetPosition(finalTorchPos);
    m_torch->Update(gameContext);

    // プレイヤーのモーションを更新
    m_animator.Update(dt);

    if (m_effectManager)
    {
        m_effectManager->Update(gameContext);
    }

    // 足音の再生処理
    if (isMoving && isGrounded)
    {
        m_footstepTimer += dt;
        float currentInterval = m_isDashing ? RUN_INTERVAL : WALK_INTERVAL;

        if (m_footstepTimer >= currentInterval)
        {
            m_footstepTimer = 0.0f;

            // 再生前に現在の足音を止める
            AudioManager::GetInstance().StopSE(L"Resources/Sounds/Walk.wav");
            AudioManager::GetInstance().StopSE(L"Resources/Sounds/Run.wav");

            // その後に再生
            const wchar_t* soundPath = m_isDashing ? L"Resources/Sounds/Run.wav" : L"Resources/Sounds/Walk.wav";
            AudioManager::GetInstance().PlaySE(soundPath, 0.3f);
        }
    }
    else
    {
        m_footstepTimer = 0.0f;
        AudioManager::GetInstance().StopSE(L"Resources/Sounds/Walk.wav");
        AudioManager::GetInstance().StopSE(L"Resources/Sounds/Run.wav");
    }

    // アイテムやドアのインタラクト判定
    m_canInteract = false;
    DirectX::XMFLOAT3 camPos = m_camera->GetPosition();
    DirectX::XMVECTOR camPosVec = DirectX::XMLoadFloat3(&camPos);
    DirectX::XMFLOAT3 fwd = m_camera->GetForward();
    DirectX::XMVECTOR fwdVec = DirectX::XMLoadFloat3(&fwd);
    float minDistance = INTERACT_DISTANCE;
    Stage* mutableStage = const_cast<Stage*>(stage);

    auto targetObjIt = mutableStage->m_dynamicObjects.end();
    ItemComponent* foundItemComp = nullptr; // 見つけたアイテムコンポーネントを記憶
    DoorComponent* foundDoorComp = nullptr; // 見つけたドアコンポーネントを記憶

    // コンポーネント経由でアイテムやドア(Box/Sphere両対応)とのレイキャスト判定を取る
    for (auto it = mutableStage->m_dynamicObjects.begin(); it != mutableStage->m_dynamicObjects.end(); ++it)
    {
        float hitDist = FLT_MAX;
        bool hasHit = false;
        DirectX::XMFLOAT3 hitCenter(0.0f, 0.0f, 0.0f); // 初期化

        for (auto& comp : (*it)->GetAllComponents())
        {
            if (auto* sphereCol = dynamic_cast<SphereColliderComponent*>(comp.get()))
            {
                if (sphereCol->enabled)
                {
                    float d = 0.0f;
                    DirectX::BoundingSphere sphere = sphereCol->GetWorldSphere((*it)->GetPosition());
                    if (sphere.Intersects(camPosVec, fwdVec, d))
                    {
                        if (d < hitDist)
                        {
                            hitDist = d;
                            hasHit = true;
                            hitCenter = sphere.Center;
                        }
                    }
                }
            }
            else if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
            {
                if (boxCol->enabled)
                {
                    float d = 0.0f;
                    DirectX::BoundingOrientedBox obb = boxCol->GetWorldOBB((*it)->GetPosition(), (*it)->GetRotation());
                    if (obb.Intersects(camPosVec, fwdVec, d))
                    {
                        if (d < hitDist)
                        {
                            hitDist = d;
                            hasHit = true;
                            hitCenter = obb.Center;
                        }
                    }
                }
            }
        }

        if (hasHit && hitDist < minDistance)
        {
            // 対象が指定のコンポーネントを持っているか取得する
            ItemComponent* tempItemComp = (*it)->GetComponent<ItemComponent>();
            DoorComponent* tempDoorComp = (*it)->GetComponent<DoorComponent>();

            // どちらかの機能を持っている場合のみターゲットとして登録する
            if (tempItemComp != nullptr || tempDoorComp != nullptr)
            {
                minDistance = hitDist;
                m_canInteract = true;
                m_interactTargetPos = hitCenter;
                targetObjIt = it;

                // 見つけたコンポーネントを確定させる
                foundItemComp = tempItemComp;
                foundDoorComp = tempDoorComp;
            }
        }
    }

    // プレイヤーがキーを押して、かつインタラクト可能な場合の処理
    if (state.F && !m_prevF && m_canInteract && targetObjIt != mutableStage->m_dynamicObjects.end())
    {
        if (foundItemComp)
        {
            DirectX::SimpleMath::Vector3 itemPos = (*targetObjIt)->GetPosition();
            bool added = foundItemComp->OnPickedUp(m_inventory, m_effectManager.get(), itemPos);

            // インベントリへの追加に成功した場合、ワールドからオブジェクトを消去する
            if (added)
            {
                mutableStage->m_dynamicObjects.erase(targetObjIt);

                if (auto* gm = GameManager::GetInstance())
                {
                    // マップセーブ処理等
                }

                m_canInteract = false;
                foundItemComp = nullptr;
            }
        }
        else if (foundDoorComp)
        {
            // 相手がドアならドアの開閉・ヒューズ着脱ロジックを呼ぶ
            foundDoorComp->OnInteract(this);
        }
    }

    m_prevF = state.F;
}

/**
 * @brief プレイヤーの描画
 *
 * @param gameContext ゲーム全体の共有データ
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void Player::Render(GameContext& gameContext, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, bool showHitboxes)
{
    // 3人称視点の時のみ、プレイヤーのモデルを描画する
    if (m_camera->GetIsThirdPerson())
    {
        m_animator.Render(gameContext.deviceResources.GetD3DDeviceContext(), gameContext.commonStates, view, proj,
                          m_position, m_camera->GetYaw(), m_torch->GetPosition(), m_torch->GetColor(),
                          m_torch->GetRange());
    }

    if (gameContext.hasOverrideCamera && m_debugSphere)
    {
        auto markerWorld =
            DirectX::SimpleMath::Matrix::CreateScale(0.3f) *
            DirectX::SimpleMath::Matrix::CreateTranslation(m_position.x, m_position.y + m_height * 0.5f, m_position.z);

        m_debugSphere->Draw(markerWorld, view, proj, DirectX::Colors::DeepSkyBlue);
    }

    bool isSelected = false;
    const auto& sel = EditorSelection::GetInstance().GetSelectedObject();
    if (sel.has_value() && sel->name == "Player")
        isSelected = true;

    // コンポーネントが持つ情報を使ってワイヤーフレームを描画する
    if (gameContext.hasOverrideCamera && isSelected && m_debugSphere)
    {
        if (auto* collider = GetComponent<SphereColliderComponent>())
        {
            auto sphere = collider->GetWorldSphere(m_position);
            auto colliderWorld = DirectX::SimpleMath::Matrix::CreateScale(sphere.Radius * 2.0f) *
                                 DirectX::SimpleMath::Matrix::CreateTranslation(sphere.Center);

            m_debugSphere->Draw(colliderWorld, view, proj, DirectX::Colors::LimeGreen, nullptr, true /*wireframe*/);
        }
    }

    // エフェクトの描画
    if (m_effectManager)
    {
        m_effectManager->Render(gameContext, view, proj, m_camera->GetPosition());
    }

    // インベントリの描画
    if (m_isInventoryOpen)
    {
        m_inventory.Draw(gameContext);
    }

    // デバッグ用当たり判定の描画もコンポーネントから取得する
    if (showHitboxes && m_debugSphere)
    {
        if (auto* collider = GetComponent<SphereColliderComponent>())
        {
            auto sphere = collider->GetWorldSphere(m_position);
            auto debugWorld = DirectX::SimpleMath::Matrix::CreateScale(sphere.Radius * 2.0f) *
                              DirectX::SimpleMath::Matrix::CreateTranslation(sphere.Center);

            m_debugSphere->Draw(debugWorld, view, proj, DirectX::Colors::LimeGreen, nullptr, true);
        }
    }
}

/**
 * @brief 敵に捕まった際の死亡演出を開始する
 *
 * @param enemyFacePos 演出時にカメラを強制的に向ける敵の顔のワールド座標
 */
void Player::CatchByEnemy(DirectX::XMFLOAT3 enemyFacePos)
{
    // 捕まったら敵の顔を強制的に向く
    if (!m_isDying && !m_isDead)
    {
        m_isDying = true;
        m_deathTimer = 0.0f;
        m_enemyFacePos = enemyFacePos;
        m_isInventoryOpen = false;
    }
}