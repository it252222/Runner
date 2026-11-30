#pragma once
#include "GameContext.h"
#include <DirectXMath.h>
#include <SimpleMath.h>
#include <cmath>

// プレイヤーの視点を制御するクラス
class Camera
{
private:
    // カメラ調整用の定数パラメータ
    static constexpr float BASE_SENSITIVITY = 0.003f; // 基本のマウス感度
    static constexpr float PITCH_LIMIT = 1.5f;        // 上下視点の角度制限

    static constexpr float CAMERA_SMOOTHING_SPEED = 15.0f; // カメラの追従遅延速度
    static constexpr float HEADBOB_WALK_FREQ = 8.0f;       // 歩行時の頭の揺れの頻度
    static constexpr float HEADBOB_DASH_FREQ = 10.0f;      // ダッシュ時の頭の揺れ頻度
    static constexpr float HEADBOB_WALK_AMP = 0.06f;       // 歩行時の揺れの大きさ
    static constexpr float HEADBOB_DASH_AMP = 0.12f;       // ダッシュ時の揺れの大きさ

    static constexpr float JUMP_SCARE_SHAKE_MAX = 0.15f;   // ジャンプスケア発生時のカメラ揺れの最大値
    static constexpr float JUMP_SCARE_PITCH_OFFSET = 1.0f; // ジャンプスケア時の視線ピッチオフセット
    static constexpr float THIRD_PERSON_DISTANCE = 3.0f;   // 3人称視点時のプレイヤーからのカメラ後退距離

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

    // 視点の切り替え
    void ToggleThirdPerson()
    {
        m_isThirdPerson = !m_isThirdPerson;
    }
    bool GetIsThirdPerson() const
    {
        return m_isThirdPerson;
    }

    // Fogの設定
    void SetFogEnabled(bool enabled)
    {
        m_fogEnabled = enabled;
    }
    bool IsFogEnabled() const
    {
        return m_fogEnabled;
    }

    void SetFogColor(const DirectX::SimpleMath::Color& color)
    {
        m_fogColor = color;
    }
    DirectX::SimpleMath::Color GetFogColor() const
    {
        return m_fogColor;
    }

    void SetFogRange(float start, float end)
    {
        m_fogStart = start;
        m_fogEnd = end;
    }
    float GetFogStart() const
    {
        return m_fogStart;
    }
    float GetFogEnd() const
    {
        return m_fogEnd;
    }

private:
    DirectX::XMFLOAT3 m_position; // カメラの現在のワールド座標

    float m_yaw;         // 水平方向の回転角
    float m_pitch;       // 垂直方向の回転角
    float m_targetYaw;   // 水平方向の目標回転角
    float m_targetPitch; // 垂直方向の目標回転角

    float m_headBobTimer;   // 揺れアニメーション用タイマー
    float m_headBobOffsetY; // 揺れによって発生するY軸方向のオフセット値
    bool m_isThirdPerson;   // 3人称視点モードが有効かどうかを示すフラグ

    bool m_fogEnabled;                     // Fogの有効/無効
    DirectX::SimpleMath::Color m_fogColor; // Fogの色
    float m_fogStart;                      // Fogが始まる距離
    float m_fogEnd;                        // Fogが最大濃度になる距離
};