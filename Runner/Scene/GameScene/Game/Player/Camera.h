#pragma once
#include "GameContext.h"
#include <DirectXMath.h>
#include <cmath>

/**
 * @brief プレイヤーの視点を制御するカメラクラス
 */
class Camera
{
private:
    static constexpr float BASE_SENSITIVITY = 0.003f; // 基本のマウス感度
    static constexpr float PITCH_LIMIT = 1.5f;        // 上下視点の制限（ラジアン）

    static constexpr float CAMERA_SMOOTHING_SPEED = 15.0f; // カメラの移動ラグ
    static constexpr float HEADBOB_WALK_FREQ = 8.0f;       // 歩きのカメラ揺れ頻度
    static constexpr float HEADBOB_DASH_FREQ = 10.0f;      // 走りのカメラ揺れ頻度
    static constexpr float HEADBOB_WALK_AMP = 0.06f;       // 歩きのカメラ揺れ幅
    static constexpr float HEADBOB_DASH_AMP = 0.12f;       // 走りのカメラ揺れ幅

    static constexpr float JUMP_SCARE_SHAKE_MAX = 0.15f;   // ジャンプスケアのカメラ揺れ
    static constexpr float JUMP_SCARE_PITCH_OFFSET = 1.0f; // ジャンプスケアの揺れ幅
    static constexpr float THIRD_PERSON_DISTANCE = 3.0f;   // 3人称視点時のカメラ後退距離

public:
    Camera();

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

    void ToggleThirdPerson()
    {
        m_isThirdPerson = !m_isThirdPerson;
    }
    bool GetIsThirdPerson() const
    {
        return m_isThirdPerson;
    }

private:
    DirectX::XMFLOAT3 m_position;

    float m_yaw;
    float m_pitch;
    float m_targetYaw;
    float m_targetPitch;

    float m_headBobTimer;
    float m_headBobOffsetY;
    bool m_isThirdPerson;
};