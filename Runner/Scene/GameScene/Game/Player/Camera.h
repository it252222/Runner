#pragma once
#include "GameContext.h"
#include <DirectXMath.h>
#include <cmath>

class Camera
{
private:
    // 定数パラメーター
    static constexpr float CAMERA_SMOOTHING_SPEED = 15.0f; // カメラの移動ラグ
    static constexpr float HEADBOB_WALK_FREQ = 8.0f;       // 歩きのカメラ揺れ
    static constexpr float HEADBOB_DASH_FREQ = 10.0f;      // 走りのカメラ揺れ
    static constexpr float HEADBOB_WALK_AMP = 0.06f;       // 歩きのカメラ揺れ
    static constexpr float HEADBOB_DASH_AMP = 0.12f;       // 走りのカメラ揺れ

    static constexpr float JUMP_SCARE_SHAKE_MAX = 0.15f;   // ジャンプすケアのカメラ揺れ
    static constexpr float JUMP_SCARE_PITCH_OFFSET = 1.0f; // ジャンプすケアの揺れ幅

    // 3人称視点用の定数
    static constexpr float THIRD_PERSON_DISTANCE = 3.0f; // プレイヤーからどれくらい後ろにカメラを引くか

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

    // 描画用のビュー行列を取得する（ここで3人称のオフセットを計算）
    DirectX::XMMATRIX GetViewMatrix() const;

    float GetYaw() const
    {
        return m_yaw;
    }
    float GetPitch() const
    {
        return m_pitch;
    }

    // 3人称視点の切り替え用関数
    void ToggleThirdPerson()
    {
        m_isThirdPerson = !m_isThirdPerson;
    }

    // ★追加: 現在3人称視点かどうかを外部から取得する関数
    bool GetIsThirdPerson() const
    {
        return m_isThirdPerson;
    }

private:
    // 内部変数
    DirectX::XMFLOAT3 m_position; // ※常に1人称（プレイヤーの頭）の座標を保持する

    float m_yaw;
    float m_pitch;
    float m_targetYaw;
    float m_targetPitch;

    float m_headBobTimer;
    float m_headBobOffsetY;

    // 3人称視点フラグ
    bool m_isThirdPerson;
};