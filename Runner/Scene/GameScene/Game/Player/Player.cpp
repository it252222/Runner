#include "pch.h"
#include "Player.h"
#include <cmath>
#include <cstdlib>
#include "InputManager.h"
#include "../../../../AudioManager.h"
#include "EditorSelection.h"
#include "Engine/Component/SphereColliderComponent.h"
#include "../GameManager.h"
#include "Scene/GameScene/Game/Component/ItemComponent.h"
#include "Scene/GameScene/Game/Component/DoorComponent.h" // ★追加: DoorComponent のインクルード（パスはプロジェクトに合わせて調整してください）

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

    // エフェクトを作成
    m_effectManager = std::make_unique<EffectManager>();
    m_effectManager->Initialize(gameContext.deviceResources.GetD3DDevice(),
                                gameContext.deviceResources.GetD3DDeviceContext());

    // プレイヤーアニメーターの初期化
    m_animator.Initialize(gameContext.deviceResources.GetD3DDevice(),
                          gameContext.deviceResources.GetD3DDeviceContext());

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

    // カーソルの表示
    if (GetForegroundWindow() == hwnd)
    {
        // インベントリ処理
        if (m_isInventoryOpen)
        {
            while (ShowCursor(TRUE) < 0)
                ;
            m_inventory.Update(gameContext);
            return;
        }

        // escキーでマウスポインタを表示する
        if (state.Escape)
        {
            while (ShowCursor(TRUE) < 0)
                ;
            m_inventory.Update(gameContext);
            return;
        }

        // ImGuiのUIを触れるよう、カーソルは常に表示しておく
        while (ShowCursor(TRUE) < 0)
            ;

        // 前回のマウス座標を記憶
        static int prevMouseX = mouseState.x;
        static int prevMouseY = mouseState.y;

        if (justClosed)
        {
            // インベントリを閉じた直後は視点を飛ばさない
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

        // 次のフレームのために現在の座標を保存
        prevMouseX = mouseState.x;
        prevMouseY = mouseState.y;
    }
    else
    {
        while (ShowCursor(TRUE) < 0)
            ;
    }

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

    // 球コライダーコンポーネント経由で当たり判定を行う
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

    // アイテムのインタラクト判定
    m_canInteract = false;
    DirectX::XMFLOAT3 camPos = m_camera->GetPosition();
    DirectX::XMVECTOR camPosVec = DirectX::XMLoadFloat3(&camPos);
    DirectX::XMFLOAT3 fwd = m_camera->GetForward();
    DirectX::XMVECTOR fwdVec = DirectX::XMLoadFloat3(&fwd);
    float minDistance = INTERACT_DISTANCE;
    Stage* mutableStage = const_cast<Stage*>(stage);

    auto targetObjIt = mutableStage->m_dynamicObjects.end();
    ItemComponent* foundItemComp = nullptr; // 見つけたアイテムコンポーネントを記憶
    DoorComponent* foundDoorComp = nullptr; // ★追加: 見つけたドアコンポーネントを記憶

    // コンポーネント経由でアイテムとの当たり判定を取る
    for (auto it = mutableStage->m_dynamicObjects.begin(); it != mutableStage->m_dynamicObjects.end(); ++it)
    {
        auto* itemCollider = (*it)->GetComponent<SphereColliderComponent>();
        if (itemCollider && itemCollider->enabled)
        {
            float dist = 0.0f;
            DirectX::BoundingSphere sphere = itemCollider->GetWorldSphere((*it)->GetPosition());

            if (sphere.Intersects(camPosVec, fwdVec, dist))
            {
                if (dist < minDistance)
                {
                    minDistance = dist;
                    m_canInteract = true;
                    m_interactTargetPos = sphere.Center;
                    targetObjIt = it;

                    // オブジェクトが ItemComponent か DoorComponent を持っているかチェック
                    foundItemComp = (*it)->GetComponent<ItemComponent>();
                    foundDoorComp = (*it)->GetComponent<DoorComponent>();
                }
            }
        }
    }

    // プレイヤーが [F] キーを押して、かつインタラクト可能な場合の処理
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
            // ★追加: 相手がドアならドアの開閉・ヒューズ着脱ロジックを呼ぶ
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