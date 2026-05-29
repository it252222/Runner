#include "pch.h"
#include "Player.h"
#include <cmath> 
#include <Mouse.h>

using namespace DirectX;

// ★修正：m_yaw(0.0f), m_pitch(0.0f) の初期化を追加
Player::Player()
    : m_position(0, 0, 0), m_velocity(0, 0, 0), m_radius(0.6f), m_height(1.6f), m_moveSpeed(5.0f), m_yaw(0.0f),
      m_pitch(0.0f)
{
}

void Player::Initialize(GameContext& gameContext, XMFLOAT3 startPos)
{
    m_position = startPos;
    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);
}

void Player::Update(GameContext& gameContext, const Stage* stage)
{
    float dt = float(gameContext.timer.GetElapsedSeconds());
    auto state = DirectX::Keyboard::Get().GetState();

    auto mouseState = Mouse::Get().GetState();
    HWND hwnd = gameContext.deviceResources.GetWindow();

    // ウィンドウがアクティブの時だけ視点を動かす
    if (GetForegroundWindow() == hwnd)
    {
        // ウィンドウのサイズを取得して、中心の座標を計算
        RECT rect;
        GetClientRect(hwnd, &rect);
        int centerX = (rect.right - rect.left) / 2;
        int centerY = (rect.bottom - rect.top) / 2;

        // 中心からのマウスが動いた量を計算
        float dx = float(mouseState.x - centerX);
        float dy = float(mouseState.y - centerY);

        // ズレを角度に足す
        float sensitivity = 0.003f;
        m_yaw += dx * sensitivity;
        m_pitch -= dy * sensitivity;

        // 真上や真下を見すぎないように制限
        if (m_pitch > 1.5f)
            m_pitch = 1.5f;
        if (m_pitch < -1.5f)
            m_pitch = -1.5f;

        // マウスカーソルをウィンドウの真ん中に強制的に戻す
        POINT pt = {centerX, centerY};
        ClientToScreen(hwnd, &pt); // ウィンドウ内座標から、モニター全体の座標に変換
        SetCursorPos(pt.x, pt.y);  // カーソルをワープさせる

        // ゲーム中はマウスカーソルを非表示にする
        while (ShowCursor(FALSE) >= 0)
            ;
    }
    else
    {
        // 別のウィンドウを操作している時はカーソルを表示する
        while (ShowCursor(TRUE) < 0)
            ;
    }

    // =========================================================
    // 2. 移動処理 (W,A,S,D)
    // =========================================================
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

    // プレイヤーの向きに合わせて移動ベクトルを回転
    XMMATRIX rot = XMMatrixRotationY(m_yaw);
    XMVECTOR moveVec = XMVectorSet(moveX, 0.0f, moveZ, 0.0f);
    moveVec = XMVector3TransformNormal(moveVec, rot);

    XMFLOAT3 move;
    XMStoreFloat3(&move, moveVec);

    // =========================================================
    // 3. 壁との当たり判定（壁ずり処理）
    // =========================================================
    m_position.x += move.x;
    BoundingSphere sphereX(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    if (stage->CheckWallCollision(sphereX))
        m_position.x -= move.x;

    m_position.z += move.z;
    BoundingSphere sphereZ(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    if (stage->CheckWallCollision(sphereZ))
        m_position.z -= move.z;

    // =========================================================
    // 4. 重力と床の判定
    // =========================================================
    m_velocity.y -= 15.0f * dt;
    m_position.y += m_velocity.y * dt;

    BoundingSphere sphereY(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    float groundY = 0.0f;
    if (stage->CheckFloorCollision(sphereY, groundY))
    {
        if (m_position.y < groundY)
        {
            m_position.y = groundY;
            m_velocity.y = 0.0f;
            if (state.Space)
                m_velocity.y = 6.0f;
        }
    }

    // =========================================================
    // 5. 松明の位置の更新
    // =========================================================
    XMVECTOR torchOffset = XMVectorSet(0.3f, m_height * 0.7f, 0.4f, 0.0f);
    XMVECTOR rotatedOffset = XMVector3TransformNormal(torchOffset, rot);

    XMVECTOR playerPosVec = XMLoadFloat3(&m_position);
    XMFLOAT3 finalTorchPos;
    XMStoreFloat3(&finalTorchPos, playerPosVec + rotatedOffset);

    m_torch->SetPosition(finalTorchPos);
    m_torch->Update(gameContext);
}

// =========================================================
// 以下、ファイル末尾に追加するカメラ位置計算関数
// =========================================================
XMFLOAT3 Player::GetCameraPosition() const
{
    return XMFLOAT3(m_position.x, m_position.y + m_height, m_position.z);
}

// 角度から「向いている方向（前方向ベクトル）」を計算
XMFLOAT3 Player::GetForwardVector() const
{
    float fwdX = sin(m_yaw) * cos(m_pitch);
    float fwdY = sin(m_pitch);
    float fwdZ = cos(m_yaw) * cos(m_pitch);
    return XMFLOAT3(fwdX, fwdY, fwdZ);
}

// カメラの位置 ＋ 前方向ベクトル ＝ 「注視点」
XMFLOAT3 Player::GetCameraTarget() const
{
    XMFLOAT3 camPos = GetCameraPosition();
    XMFLOAT3 fwd = GetForwardVector();
    return XMFLOAT3(camPos.x + fwd.x, camPos.y + fwd.y, camPos.z + fwd.z);
}