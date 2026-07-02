#pragma once
#include "GameContext.h"
#include <DirectXMath.h>
#include <cmath>

class Camera
{
private:
    // ==========================================
    // 定数パラメーター（調整用）
    // ==========================================
    static constexpr float CAMERA_SMOOTHING_SPEED = 10.0f;
    static constexpr float HEADBOB_WALK_FREQ = 12.0f;
    static constexpr float HEADBOB_DASH_FREQ = 18.0f;
    static constexpr float HEADBOB_WALK_AMP = 0.06f;
    static constexpr float HEADBOB_DASH_AMP = 0.12f;

    static constexpr float JUMP_SCARE_SHAKE_MAX = 0.15f;
    static constexpr float JUMP_SCARE_PITCH_OFFSET = 1.0f;

public:
    Camera();

    // ★ 引数に startYaw を追加
    void Initialize(DirectX::XMFLOAT3 startPos, float startYaw);

    void Update(float dt, DirectX::XMFLOAT3 playerPos, float playerHeight, float mouseDx, float mouseDy,
                bool isGrounded, bool isMoving, bool isDashing);

    void UpdateJumpScare(float dt, DirectX::XMFLOAT3 playerPos, float playerHeight, DirectX::XMFLOAT3 enemyFacePos,
                         float timer, float duration);

    DirectX::XMFLOAT3 GetPosition() const;
    DirectX::XMFLOAT3 GetTarget() const;
    DirectX::XMFLOAT3 GetForward() const;
    DirectX::XMMATRIX GetViewMatrix() const;

    float GetYaw() const
    {
        return m_yaw;
    }
    float GetPitch() const
    {
        return m_pitch;
    }

private:
    // ==========================================
    // 内部変数（ステータス・コンポーネント）
    // ==========================================
    DirectX::XMFLOAT3 m_position;

    float m_yaw;
    float m_pitch;
    float m_targetYaw;
    float m_targetPitch;

    float m_headBobTimer;
    float m_headBobOffsetY;
};