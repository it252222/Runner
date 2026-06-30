#include "pch.h"
#include "Player.h"
#include <cmath>
#include <Mouse.h>
#include <cstdlib>

using namespace DirectX;

/**
 * @brief Playerクラスのコンストラクタ
 */
Player::Player()
    : m_position(0, 0, 0)
    , m_velocity(0, 0, 0)
    , m_radius(0.6f)
    , m_height(1.6f)
    , m_moveSpeed(5.0f)
    , m_yaw(0.0f)
    , m_pitch(0.0f)
{
}

/**
 * @brief プレイヤーの各種コンポーネントの初期化
 * 
 * @param gameContext コンテキスト
 * @param startPos プレイヤーの初期配置座標
 */
void Player::Initialize(GameContext& gameContext, XMFLOAT3 startPos)
{
    m_position = startPos;

    // 松明とインベントリの生成
    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);
    m_inventory.Initialize(gameContext);

    // UIとエフェクトの初期化
    m_interactUI = std::make_unique<InteractUI>();
    m_interactUI->Initialize(gameContext);

    m_effectManager = std::make_unique<EffectManager>();
    m_effectManager->Initialize(gameContext.deviceResources.GetD3DDevice(),
                                gameContext.deviceResources.GetD3DDeviceContext());
}

/**
 * @brief プレイヤーの移動、ジャンプ、視点操作、当たり判定、アイテム取得処理を更新する
 * 
 * @param gameContext コンテキスト
 * @param stage ステージ情報
 */
void Player::Update(GameContext& gameContext, const Stage* stage)
{
    float dt = float(gameContext.timer.GetElapsedSeconds());

    // 死亡演出が開始されている場合の専用処理
    if (m_isDying)
    {
        m_deathTimer += dt;

        // 敵の顔の位置と現在のカメラ位置から、向くべき方向のベクトルを算出する
        DirectX::XMFLOAT3 camPos = GetCameraPosition();
        float dx = m_enemyFacePos.x - camPos.x;
        float dy = m_enemyFacePos.y - camPos.y + JUMP_SCARE_PITCH_OFFSET; // 見上げるための高さ補正
        float dz = m_enemyFacePos.z - camPos.z;
        float distXZ = sqrt(dx * dx + dz * dz);

        // ベクトルから目標となる水平角度と垂直角度を求める
        float targetYaw = atan2(dx, dz);
        float targetPitch = atan2(dy, distXZ);

        // 演出の経過時間に応じて、画面の揺れ幅を徐々に大きくする
        float shakeIntensity = JUMP_SCARE_SHAKE_MAX * (m_deathTimer / JUMP_SCARE_DURATION);
        float randYaw = ((rand() % 100) / 100.0f - 0.5f) * shakeIntensity;
        float randPitch = ((rand() % 100) / 100.0f - 0.5f) * shakeIntensity;

        // 目標の角度にランダムな揺れを加算して視点を強制的に固定する
        m_yaw = targetYaw + randYaw;
        m_pitch = targetPitch + randPitch;

        // 視点の変更に合わせて、持っている松明の光源位置も追従させる
        XMVECTOR torchOffset = XMVectorSet(0.3f, m_height * 0.7f, 1.0f, 0.0f);
        XMVECTOR rotatedOffset = XMVector3TransformNormal(torchOffset, XMMatrixRotationY(m_yaw));
        XMVECTOR playerPosVec = XMLoadFloat3(&m_position);
        XMFLOAT3 finalTorchPos;
        XMStoreFloat3(&finalTorchPos, playerPosVec + rotatedOffset);
        m_torch->SetPosition(finalTorchPos);
        m_torch->Update(gameContext);

        if (m_effectManager)
            m_effectManager->Update(gameContext);

        // 規定の演出時間が終了した時点で完全な死亡状態へ移行させる
        if (m_deathTimer > JUMP_SCARE_DURATION)
        {
            m_isDead = true;

            // シーン遷移前に非表示になっているマウスカーソルを確実に再表示させる
            while (ShowCursor(TRUE) < 0)
                ;
        }

        // 死亡中はこれ以下の通常の移動・操作処理をブロックする
        return;
    }

    auto state = DirectX::Keyboard::Get().GetState();
    auto mouseState = Mouse::Get().GetState();
    HWND hwnd = gameContext.deviceResources.GetWindow();

    bool justClosed = false;

    // Tabキーによるインベントリの開閉制御
    if (state.Tab && !m_prevTabState)
    {
        m_isInventoryOpen = !m_isInventoryOpen;
        if (!m_isInventoryOpen)
        {
            justClosed = true;
        }
    }
    m_prevTabState = state.Tab;

    // アクティブウィンドウの場合のみマウス操作を受け付ける
    if (GetForegroundWindow() == hwnd)
    {
        // インベントリを開いている間はカーソルを表示し、UIの操作のみを行う
        if (m_isInventoryOpen)
        {
            while (ShowCursor(TRUE) < 0)
                ;
            m_inventory.Update(gameContext);
            return;
        }

        // ウィンドウの中心座標を計算する
        RECT rect;
        GetClientRect(hwnd, &rect);
        int centerX = (rect.right - rect.left) / 2;
        int centerY = (rect.bottom - rect.top) / 2;

        // インベントリを閉じた直後は視点が飛ばないようにカーソル位置を中心に戻す
        if (justClosed)
        {
            POINT pt = {centerX, centerY};
            ClientToScreen(hwnd, &pt);
            SetCursorPos(pt.x, pt.y);
        }
        else
        {
            // マウスの移動量から視点の回転量を計算する
            float dx = float(mouseState.x - centerX);
            float dy = float(mouseState.y - centerY);

            float sensitivity = 0.003f;
            m_yaw += dx * sensitivity;
            m_pitch -= dy * sensitivity;

            // 首の上下角度が真上・真下を超えないように制限をかける
            if (m_pitch > 1.5f)
                m_pitch = 1.5f;
            if (m_pitch < -1.5f)
                m_pitch = -1.5f;

            // マウスカーソルを常にウィンドウの中心に固定し続ける
            POINT pt = {centerX, centerY};
            ClientToScreen(hwnd, &pt);
            SetCursorPos(pt.x, pt.y);
        }

        // ゲームプレイ中はカーソルを非表示にする
        while (ShowCursor(FALSE) >= 0)
            ;
    }
    else
    {
        // ウィンドウが非アクティブになった場合はカーソルを表示する
        while (ShowCursor(TRUE) < 0)
            ;
    }

    // WASDキーによるローカル空間での移動量の計算
    float moveX = 0.0f;
    float moveZ = 0.0f;
    if (state.W)
        moveZ += m_moveSpeed * dt;
    if (state.S)
        moveZ -= m_moveSpeed * dt;
    if (state.A)
        moveX -= m_moveSpeed * dt;
    if (state.D)
        moveX += m_moveSpeed * dt;

    // カメラの向き（Yaw）を用いて、ローカルの移動量をワールド空間の移動量に変換する
    float s = sin(m_yaw);
    float c = cos(m_yaw);
    float finalMoveX = (moveX * c) + (moveZ * s);
    float finalMoveZ = (moveX * -s) + (moveZ * c);

    // X軸方向の壁との当たり判定
    m_position.x += finalMoveX;
    BoundingSphere sphereX(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    if (stage->CheckWallCollision(sphereX))
        m_position.x -= finalMoveX; // 衝突した場合は移動をキャンセル

    // Z軸方向の壁との当たり判定
    m_position.z += finalMoveZ;
    BoundingSphere sphereZ(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    if (stage->CheckWallCollision(sphereZ))
        m_position.z -= finalMoveZ; // 衝突した場合は移動をキャンセル

    // 重力の適用と落下処理
    m_velocity.y -= GRAVITY * dt;
    m_position.y += m_velocity.y * dt;

    // Y軸との当たり判定とジャンプ処理
    BoundingSphere sphereY(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    float groundY = 0.0f;
    if (stage->CheckFloorCollision(sphereY, groundY))
    {
        // 床より下にめり込んでいる場合は、床の高さまで押し上げる
        if (m_position.y < groundY)
        {
            m_position.y = groundY;
            m_velocity.y = 0.0f;

            // 着地している状態でのみジャンプを許可する
            if (state.Space)
                m_velocity.y = JUMP_SPEED;
        }
    }

    // 松明の位置をプレイヤーの右前方に追従させる
    XMVECTOR torchOffset = XMVectorSet(0.3f, m_height * 0.7f, 1.0f, 0.0f);
    XMVECTOR rotatedOffset = XMVector3TransformNormal(torchOffset, XMMatrixRotationY(m_yaw));
    XMVECTOR playerPosVec = XMLoadFloat3(&m_position);
    XMFLOAT3 finalTorchPos;
    XMStoreFloat3(&finalTorchPos, playerPosVec + rotatedOffset);

    m_torch->SetPosition(finalTorchPos);
    m_torch->Update(gameContext);

    if (m_effectManager)
    {
        m_effectManager->Update(gameContext);
    }

    // アイテムとのインタラクト（拾う）判定処理
    m_canInteract = false;
    DirectX::XMFLOAT3 camPos = GetCameraPosition();
    DirectX::XMVECTOR camPosVec = DirectX::XMLoadFloat3(&camPos);
    DirectX::XMFLOAT3 fwd = GetForwardVector();
    DirectX::XMVECTOR fwdVec = DirectX::XMLoadFloat3(&fwd);

    float minDistance = INTERACT_DISTANCE;
    Stage* mutableStage = const_cast<Stage*>(stage);
    auto targetIt = mutableStage->m_goldenBars.end();

    // 視界レイヤー（Raycast）を使用して、カメラの中央かつ最も近いアイテムを探索する
    for (auto it = mutableStage->m_goldenBars.begin(); it != mutableStage->m_goldenBars.end(); ++it)
    {
        float dist = 0.0f;
        if ((*it)->GetCollider().Intersects(camPosVec, fwdVec, dist))
        {
            if (dist < minDistance)
            {
                minDistance = dist;
                m_canInteract = true;
                m_interactTargetPos = (*it)->GetCollider().Center;
                targetIt = it;
            }
        }
    }

    // アイテムを見つめている状態でFキーを押した場合の取得処理
    if (state.F && m_canInteract && targetIt != mutableStage->m_goldenBars.end())
    {
        // インベントリに空きがあればアイテムを追加する
        bool added = m_inventory.AutoAddItem(std::make_shared<GoldenBarItem>());
        if (added)
        {
            // 取得成功時のパーティクルエフェクトを発生させる
            if (m_effectManager)
            {
                m_effectManager->PlayEffect(m_interactTargetPos, EffectPresets::Fountain,
                                            DirectX::SimpleMath::Color(DirectX::Colors::Aqua));
            }

            // マップ上から取得済みのアイテムを削除する
            mutableStage->m_goldenBars.erase(targetIt);
            m_canInteract = false;
        }
    }
}

/**
 * @brief プレイヤー固有のエフェクトやUI、インベントリを描画する
 * 
 * @param gameContext コンテキスト
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void Player::Render(GameContext& gameContext, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    if (m_effectManager)
    {
        m_effectManager->Render(gameContext, view, proj, GetCameraPosition());
    }

    // アイテムを認識できる距離・角度にいる場合、UIマーカーを描画する
    if (m_canInteract && m_interactUI)
    {
        m_interactUI->Render(gameContext, m_interactTargetPos, view, proj);
    }

    // 画面の最前面に描画するため、インベントリは最後に処理する
    if (m_isInventoryOpen)
    {
        m_inventory.Draw(gameContext);
    }
}

/**
 * @brief 敵に捕まった際の死亡演出を開始する
 * 
 * @param enemyFacePos 演出時にカメラを強制的に向ける敵の顔のワールド座標
 */
void Player::CatchByEnemy(DirectX::XMFLOAT3 enemyFacePos)
{
    if (!m_isDying && !m_isDead)
    {
        m_isDying = true;
        m_deathTimer = 0.0f;
        m_enemyFacePos = enemyFacePos;

        // 演出を妨げないよう、インベントリを開いている場合は強制的に閉じる
        m_isInventoryOpen = false;
    }
}

/**
 * @brief カメラの現在位置を取得する
 * 
 * @return プレイヤーの足元座標に身長を足したワールド座標
 */
XMFLOAT3 Player::GetCameraPosition() const
{
    return XMFLOAT3(m_position.x, m_position.y + m_height, m_position.z);
}

/**
 * @brief プレイヤーが向いている方向のベクトルを取得する
 * 
 * @return Yaw/Pitchに基づく正規化された前方向ベクトル
 */
XMFLOAT3 Player::GetForwardVector() const
{
    // 三次元極座標系からデカルト座標系への変換
    float fwdX = sin(m_yaw) * cos(m_pitch);
    float fwdY = sin(m_pitch);
    float fwdZ = cos(m_yaw) * cos(m_pitch);
    return XMFLOAT3(fwdX, fwdY, fwdZ);
}

/**
 * @brief カメラの注視点を取得する
 * 
 * @return カメラ位置に前方向ベクトルを足したワールド座標
 */
XMFLOAT3 Player::GetCameraTarget() const
{
    XMFLOAT3 camPos = GetCameraPosition();
    XMFLOAT3 fwd = GetForwardVector();
    return XMFLOAT3(camPos.x + fwd.x, camPos.y + fwd.y, camPos.z + fwd.z);
}