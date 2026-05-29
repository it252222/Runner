#include "pch.h"
#include "Player.h"
#include <cmath> // ★追加：sin, cos を使うため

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

    // =========================================================
    // 1. ★追加：矢印キーによる視点の回転処理
    // =========================================================
    float turnSpeed = 2.0f * dt; // 旋回スピード
    if (state.Left)
        m_yaw -= turnSpeed;
    if (state.Right)
        m_yaw += turnSpeed;
    if (state.Up)
        m_pitch += turnSpeed;
    if (state.Down)
        m_pitch -= turnSpeed;

    // 真上や真下を見すぎないように制限（首折れ防止）
    if (m_pitch > 1.5f)
        m_pitch = 1.5f;
    if (m_pitch < -1.5f)
        m_pitch = -1.5f;

    // =========================================================
    // 2. ★修正：「向いている方向」を基準にして移動ベクトルを作る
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

    // プレイヤーの向き(m_yaw)に合わせて入力ベクトルを回転させる
    XMMATRIX rot = XMMatrixRotationY(m_yaw);
    XMVECTOR moveVec = XMVectorSet(moveX, 0.0f, moveZ, 0.0f);
    moveVec = XMVector3TransformNormal(moveVec, rot); // 向いている方向へ変換！

    XMFLOAT3 move;
    XMStoreFloat3(&move, moveVec);

    // =========================================================
    // 3. 壁との当たり判定（壁ずり処理） ※ move.x と move.z を使うように変更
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
    // 4. 重力と床の判定（前回と変更なし）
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
    // 5. ★修正：松明の位置も「向いている方向」に合わせて回転させる
    // =========================================================
    XMVECTOR torchOffset = XMVectorSet(0.3f, m_height * 0.7f, 0.4f, 0.0f); // 基本位置（右、上、前）
    XMVECTOR rotatedOffset = XMVector3TransformNormal(torchOffset, rot);   // 体の向きに合わせて回転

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