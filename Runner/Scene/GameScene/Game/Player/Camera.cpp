#include "pch.h"
#include "Camera.h"
#include "../../../../GameSettings.h"
#include <cstdlib>

using namespace DirectX;

Camera::Camera()
    : m_position(0, 0, 0), m_yaw(0.0f), m_pitch(0.0f), m_targetYaw(0.0f), m_targetPitch(0.0f), m_headBobTimer(0.0f),
      m_headBobOffsetY(0.0f), m_isThirdPerson(false)
{
}

/**
 * @brief カメラの初期化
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
 * @brief マウス入力や移動状態を基にカメラの向きと揺れを更新します。
 */
void Camera::Update(float dt, DirectX::XMFLOAT3 playerPos, float playerHeight, float mouseDx, float mouseDy,
                    bool isGrounded, bool isMoving, bool isDashing)
{
    float sensitivity = BASE_SENSITIVITY * GameSettings::GetInstance().cameraSensitivity;
    m_targetYaw += mouseDx * sensitivity;
    m_targetPitch -= mouseDy * sensitivity;

    if (m_targetPitch > PITCH_LIMIT)
        m_targetPitch = PITCH_LIMIT;
    if (m_targetPitch < -PITCH_LIMIT)
        m_targetPitch = -PITCH_LIMIT;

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
 * @brief 敵に捕まった際の強制的なカメラ演出を更新します。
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

DirectX::XMFLOAT3 Camera::GetPosition() const
{
    return m_position;
}

DirectX::XMFLOAT3 Camera::GetForward() const
{
    float fwdX = std::sin(m_yaw) * std::cos(m_pitch);
    float fwdY = std::sin(m_pitch);
    float fwdZ = std::cos(m_yaw) * std::cos(m_pitch);
    return DirectX::XMFLOAT3(fwdX, fwdY, fwdZ);
}

DirectX::XMFLOAT3 Camera::GetTarget() const
{
    DirectX::XMFLOAT3 fwd = GetForward();
    return DirectX::XMFLOAT3(m_position.x + fwd.x, m_position.y + fwd.y, m_position.z + fwd.z);
}

DirectX::XMMATRIX Camera::GetViewMatrix() const
{
    DirectX::XMVECTOR eye = DirectX::XMLoadFloat3(&m_position);
    DirectX::XMFLOAT3 fwd = GetForward();
    DirectX::XMVECTOR fwdVec = DirectX::XMLoadFloat3(&fwd);

    if (m_isThirdPerson)
    {
        eye = DirectX::XMVectorSubtract(eye, DirectX::XMVectorScale(fwdVec, THIRD_PERSON_DISTANCE));
    }

    DirectX::XMVECTOR target = DirectX::XMVectorAdd(eye, fwdVec);
    DirectX::XMVECTOR upVec = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    return DirectX::XMMatrixLookAtLH(eye, target, upVec);
}