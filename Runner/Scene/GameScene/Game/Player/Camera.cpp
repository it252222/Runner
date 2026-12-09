#include "pch.h"
#include "Camera.h"
#include "../../../../GameSettings.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

Camera::Camera()
    : m_position(0, 0, 0), m_yaw(0.0f), m_pitch(0.0f), m_targetYaw(0.0f), m_targetPitch(0.0f), m_headBobTimer(0.0f),
      m_headBobOffsetY(0.0f), m_isThirdPerson(false), m_fogEnabled(true), m_fogColor(DirectX::Colors::Black),
      m_fogStart(2.0f), m_fogEnd(20.0f)
{
}

/**
 * @brief カメラの初期位置と向きを設定して初期化する
 *
 * @param startPos 初期位置のワールド座標
 * @param startYaw 初期向きの水平角度
 */
void Camera::Initialize(DirectX::XMFLOAT3 startPos, float startYaw)
{
    m_position = startPos;
    m_yaw = startYaw;
    m_targetYaw = startYaw;
    m_pitch = 0.0f;
    m_targetPitch = 0.0f;
    m_headBobTimer = 0.0f;
    m_headBobOffsetY = 0.0f;
}

/**
 * @brief マウス入力や移動状態を更新する
 */
void Camera::Update(float dt, DirectX::XMFLOAT3 playerPos, float playerHeight, float mouseDx, float mouseDy,
                    bool isGrounded, bool isMoving, bool isDashing)
{
    // マウス感度をゲーム設定から取得して適用
    float sensitivity = BASE_SENSITIVITY * GameSettings::GetInstance().cameraSensitivity;
    m_targetYaw += mouseDx * sensitivity;
    m_targetPitch = std::clamp(m_targetPitch - mouseDy * sensitivity, -PITCH_LIMIT, PITCH_LIMIT);

    // スムージング処理
    float smoothing = 1.0f - std::exp(-CAMERA_SMOOTHING_SPEED * dt);
    m_yaw += (m_targetYaw - m_yaw) * smoothing;
    m_pitch += (m_targetPitch - m_pitch) * smoothing;

    // 接地かつ移動中の場合、足音に合わせた頭の上下揺れを計算
    if (isGrounded && isMoving)
    {
        float freq = isDashing ? HEADBOB_DASH_FREQ : HEADBOB_WALK_FREQ;
        float amp = isDashing ? HEADBOB_DASH_AMP : HEADBOB_WALK_AMP;
        m_headBobTimer += dt * freq;
        m_headBobOffsetY = -std::abs(std::sin(m_headBobTimer)) * amp;
    }
    else
    {
        // 停止中または空中では揺れをリセットし、元の高さへ滑らかに戻す
        m_headBobTimer = 0.0f;
        if (std::abs(m_headBobOffsetY) > 1e-5f)
        {
            float bobSmoothing = 1.0f - std::exp(-10.0f * dt);
            m_headBobOffsetY += (0.0f - m_headBobOffsetY) * bobSmoothing;
        }
        else
        {
            m_headBobOffsetY = 0.0f;
        }
    }

    // カメラのワールド座標をプレイヤーの位置＋目の高さ＋揺れオフセットに設定
    m_position = DirectX::XMFLOAT3(playerPos.x, playerPos.y + playerHeight + m_headBobOffsetY, playerPos.z);
}

/**
 * @brief 敵に捕まった際の強制的なカメラ演出を更新する
 */
void Camera::UpdateJumpScare(float /*dt*/, DirectX::XMFLOAT3 playerPos, float playerHeight,
                             DirectX::XMFLOAT3 enemyFacePos, float timer, float duration)
{
    // プレイヤーから敵の顔へ向けたベクトルを計算
    float dx = enemyFacePos.x - playerPos.x;
    float dy = enemyFacePos.y - (playerPos.y + playerHeight) + JUMP_SCARE_PITCH_OFFSET;
    float dz = enemyFacePos.z - playerPos.z;
    float distXZ = std::sqrt(dx * dx + dz * dz);
    float targetYaw = std::atan2(dx, dz);
    float targetPitch = std::atan2(dy, distXZ);

    // 演出中のランダムなカメラシェイク量を計算
    float progress = (duration > 0.0f) ? (timer / duration) : 1.0f;
    float shakeIntensity = JUMP_SCARE_SHAKE_MAX * progress;
    float randYaw = ((std::rand() % 100) / 100.0f - 0.5f) * shakeIntensity;
    float randPitch = ((std::rand() % 100) / 100.0f - 0.5f) * shakeIntensity;

    // 視線を強制的に敵の方向に向ける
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

/**
 * @brief カメラの前方ベクトルを計算して取得する
 */
DirectX::XMFLOAT3 Camera::GetForward() const
{
    float cosPitch = std::cos(m_pitch);
    float fwdX = std::sin(m_yaw) * cosPitch;
    float fwdY = std::sin(m_pitch);
    float fwdZ = std::cos(m_yaw) * cosPitch;
    return DirectX::XMFLOAT3(fwdX, fwdY, fwdZ);
}

DirectX::XMFLOAT3 Camera::GetTarget() const
{
    DirectX::XMFLOAT3 fwd = GetForward();
    return DirectX::XMFLOAT3(m_position.x + fwd.x, m_position.y + fwd.y, m_position.z + fwd.z);
}

/**
 * @brief 3D空間描画用のビュー行列を生成して取得する
 */
DirectX::XMMATRIX Camera::GetViewMatrix() const
{
    DirectX::XMVECTOR eye = DirectX::XMLoadFloat3(&m_position);
    DirectX::XMFLOAT3 fwd = GetForward();
    DirectX::XMVECTOR fwdVec = DirectX::XMLoadFloat3(&fwd);

    // 3人称視点の場合は、カメラ位置を前方ベクトルに沿って後方にオフセットする
    if (m_isThirdPerson)
    {
        eye = DirectX::XMVectorSubtract(eye, DirectX::XMVectorScale(fwdVec, THIRD_PERSON_DISTANCE));
    }

    DirectX::XMVECTOR target = DirectX::XMVectorAdd(eye, fwdVec);
    DirectX::XMVECTOR upVec = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    return DirectX::XMMatrixLookAtLH(eye, target, upVec);
}