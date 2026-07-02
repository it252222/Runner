#include "pch.h"
#include "Camera.h"
#include <cstdlib>

using namespace DirectX;

/**
 * @brief Cameraクラスのコンストラクタ。各種アングルと揺れパラメーターを初期化します。
 */
Camera::Camera()
    : m_position(0, 0, 0), m_yaw(0.0f), m_pitch(0.0f), m_targetYaw(0.0f), m_targetPitch(0.0f), m_headBobTimer(0.0f),
      m_headBobOffsetY(0.0f)
{
}

/**
 * @brief カメラの初期位置と初期の向きを設定します。
 * @param startPos ゲーム開始時のワールド座標
 * @param startYaw ゲーム開始時のカメラの向き（ラジアン）
 */
void Camera::Initialize(DirectX::XMFLOAT3 startPos, float startYaw)
{
    m_position = startPos;

    // ★ JSONから受け取った初期の向きをセットする
    m_yaw = startYaw;
    m_targetYaw = startYaw;

    m_pitch = 0.0f;
    m_targetPitch = 0.0f;
}

/**
 * @brief プレイヤーの入力と状態に基づき、カメラの向き（スムージング）と位置（ヘッドボブ）を更新します。
 * @param dt 前フレームからの経過時間
 * @param playerPos プレイヤーの足元のワールド座標
 * @param playerHeight プレイヤーの目の高さ
 * @param mouseDx マウスのX軸移動量
 * @param mouseDy マウスのY軸移動量
 * @param isGrounded プレイヤーが地面に接地しているか
 * @param isMoving プレイヤーが移動操作を行っているか
 * @param isDashing プレイヤーがダッシュ状態か
 */
void Camera::Update(float dt, DirectX::XMFLOAT3 playerPos, float playerHeight, float mouseDx, float mouseDy,
                    bool isGrounded, bool isMoving, bool isDashing)
{
    float sensitivity = 0.003f;
    m_targetYaw += mouseDx * sensitivity;
    m_targetPitch -= mouseDy * sensitivity;

    if (m_targetPitch > 1.5f)
        m_targetPitch = 1.5f;
    if (m_targetPitch < -1.5f)
        m_targetPitch = -1.5f;

    float smoothing = 1.0f - std::exp(-CAMERA_SMOOTHING_SPEED * dt);
    m_yaw += (m_targetYaw - m_yaw) * smoothing;
    m_pitch += (m_targetPitch - m_pitch) * smoothing;

    if (isGrounded && isMoving)
    {
        float freq = isDashing ? HEADBOB_DASH_FREQ : HEADBOB_WALK_FREQ;
        float amp = isDashing ? HEADBOB_DASH_AMP : HEADBOB_WALK_AMP;
        m_headBobTimer += dt * freq;
        m_headBobOffsetY = std::abs(std::sin(m_headBobTimer)) * amp * -1.0f;
    }
    else
    {
        m_headBobTimer = 0.0f;
        float bobSmoothing = 1.0f - std::exp(-10.0f * dt);
        m_headBobOffsetY += (0.0f - m_headBobOffsetY) * bobSmoothing;
    }

    m_position = DirectX::XMFLOAT3(playerPos.x, playerPos.y + playerHeight + m_headBobOffsetY, playerPos.z);
}

/**
 * @brief ジャンプスケア（死亡演出）中のカメラの強制的な向きと激しい揺れを計算します。
 * @param dt 前フレームからの経過時間
 * @param playerPos プレイヤーの足元のワールド座標
 * @param playerHeight プレイヤーの目の高さ
 * @param enemyFacePos 敵の顔のワールド座標
 * @param timer 演出開始からの経過時間
 * @param duration 演出の全体時間
 */
void Camera::UpdateJumpScare(float dt, DirectX::XMFLOAT3 playerPos, float playerHeight, DirectX::XMFLOAT3 enemyFacePos,
                             float timer, float duration)
{
    float dx = enemyFacePos.x - playerPos.x;
    float dy = enemyFacePos.y - (playerPos.y + playerHeight) + JUMP_SCARE_PITCH_OFFSET;
    float dz = enemyFacePos.z - playerPos.z;
    float distXZ = std::sqrt(dx * dx + dz * dz);
    float targetYaw = std::atan2(dx, dz);
    float targetPitch = std::atan2(dy, distXZ);

    float shakeIntensity = JUMP_SCARE_SHAKE_MAX * (timer / duration);
    float randYaw = ((std::rand() % 100) / 100.0f - 0.5f) * shakeIntensity;
    float randPitch = ((std::rand() % 100) / 100.0f - 0.5f) * shakeIntensity;

    m_yaw = targetYaw + randYaw;
    m_pitch = targetPitch + randPitch;

    m_targetYaw = m_yaw;
    m_targetPitch = m_pitch;

    m_position = DirectX::XMFLOAT3(playerPos.x, playerPos.y + playerHeight, playerPos.z);
}

/**
 * @brief カメラの現在位置を取得します。
 * @return 計算済みのカメラのワールド座標
 */
DirectX::XMFLOAT3 Camera::GetPosition() const
{
    return m_position;
}

/**
 * @brief カメラが向いている方向のベクトルを取得します。
 * @return Yaw/Pitchに基づく正規化された前方向ベクトル
 */
DirectX::XMFLOAT3 Camera::GetForward() const
{
    float fwdX = std::sin(m_yaw) * std::cos(m_pitch);
    float fwdY = std::sin(m_pitch);
    float fwdZ = std::cos(m_yaw) * std::cos(m_pitch);
    return DirectX::XMFLOAT3(fwdX, fwdY, fwdZ);
}

/**
 * @brief カメラの注視点を取得します。
 * @return カメラ位置に前方向ベクトルを足したワールド座標
 */
DirectX::XMFLOAT3 Camera::GetTarget() const
{
    DirectX::XMFLOAT3 fwd = GetForward();
    return DirectX::XMFLOAT3(m_position.x + fwd.x, m_position.y + fwd.y, m_position.z + fwd.z);
}

/**
 * @brief 描画パイプラインに渡すためのビュー行列（カメラ行列）を構築して取得します。
 * @return カメラの位置と向きを反映したXMMATRIX
 */
DirectX::XMMATRIX Camera::GetViewMatrix() const
{
    DirectX::XMFLOAT3 target = GetTarget();
    DirectX::XMVECTOR posVec = DirectX::XMLoadFloat3(&m_position);
    DirectX::XMVECTOR targetVec = DirectX::XMLoadFloat3(&target);
    DirectX::XMVECTOR upVec = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    return DirectX::XMMatrixLookAtLH(posVec, targetVec, upVec);
}