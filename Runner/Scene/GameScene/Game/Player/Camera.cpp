#include "pch.h"
#include "Camera.h"
#include <cstdlib>

using namespace DirectX;

Camera::Camera()
    : m_position(0, 0, 0), m_yaw(0.0f), m_pitch(0.0f), m_targetYaw(0.0f), m_targetPitch(0.0f), m_headBobTimer(0.0f),
      m_headBobOffsetY(0.0f), m_isThirdPerson(false) // 初期状態は1人称視点
{
}

/**
 * @brief カメラの初期化
 *
 * @param startPos ゲーム開始時のワールド座標
 * @param startYaw ゲーム開始時のカメラの向き
 */
void Camera::Initialize(DirectX::XMFLOAT3 startPos, float startYaw)
{
    m_position = startPos;

    m_yaw = startYaw;
    m_targetYaw = startYaw;

    m_pitch = 0.0f;
    m_targetPitch = 0.0f;
}

/**
 * @brief カメラの更新
 *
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

    // 常に「プレイヤーの目線（1人称視点の位置）」を維持する。
    // ※ここでは後ろに下げる処理は行いません。
    m_position = DirectX::XMFLOAT3(playerPos.x, playerPos.y + playerHeight + m_headBobOffsetY, playerPos.z);
}

/**
 * @brief ジャンプスケア中のカメラの強制的な向きと激しい揺れを計算する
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
 * @brief カメラの現在位置を取得する
 * @note この関数は常にプレイヤーの目線を返します。（アイテムの当たり判定等に使用）
 */
DirectX::XMFLOAT3 Camera::GetPosition() const
{
    return m_position;
}

/**
 * @brief カメラが向いている方向のベクトルを取得する
 */
DirectX::XMFLOAT3 Camera::GetForward() const
{
    float fwdX = std::sin(m_yaw) * std::cos(m_pitch);
    float fwdY = std::sin(m_pitch);
    float fwdZ = std::cos(m_yaw) * std::cos(m_pitch);
    return DirectX::XMFLOAT3(fwdX, fwdY, fwdZ);
}

/**
 * @brief 1人称視点での注視点を取得する
 */
DirectX::XMFLOAT3 Camera::GetTarget() const
{
    DirectX::XMFLOAT3 fwd = GetForward();
    return DirectX::XMFLOAT3(m_position.x + fwd.x, m_position.y + fwd.y, m_position.z + fwd.z);
}

/**
 * @brief 描画パイプラインに渡すためのビュー行列を構築して取得する
 * @note ここで3人称視点の場合のみ、描画用のカメラ位置を後ろにズラします。
 */
DirectX::XMMATRIX Camera::GetViewMatrix() const
{
    // 基本のカメラ位置（プレイヤーの頭）
    DirectX::XMVECTOR eye = DirectX::XMLoadFloat3(&m_position);

    DirectX::XMFLOAT3 fwd = GetForward();
    DirectX::XMVECTOR fwdVec = DirectX::XMLoadFloat3(&fwd);

    if (m_isThirdPerson)
    {
        // 3人称視点モード：描画用のカメラ座標だけを向いている方向の真後ろに引く
        eye = DirectX::XMVectorSubtract(eye, DirectX::XMVectorScale(fwdVec, THIRD_PERSON_DISTANCE));
    }

    // 注視点は、最終的なカメラ位置から向いている方向へ直進した場所
    DirectX::XMVECTOR target = DirectX::XMVectorAdd(eye, fwdVec);
    DirectX::XMVECTOR upVec = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    return DirectX::XMMatrixLookAtLH(eye, target, upVec);
}