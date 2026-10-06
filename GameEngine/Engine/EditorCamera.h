#pragma once

#include <DirectXMath.h>
#include "StepTimer.h"

// エディタ（Scene View）専用の自由に動かせるカメラ
class EditorCamera
{
public:
    EditorCamera();

    void Initialize(DirectX::XMFLOAT3 startPos);
    void Update(const DX::StepTimer& timer); // 入力を受け取ってカメラを動かす

    DirectX::XMMATRIX GetViewMatrix() const;
    DirectX::XMMATRIX GetProjectionMatrix(float fov, float aspectRatio, float nearZ, float farZ) const;
    DirectX::XMFLOAT3 GetPosition() const { return m_position; }

    void FocusOn(const DirectX::XMFLOAT3& targetPos, float distance = 5.0f);

private:
    DirectX::XMFLOAT3 m_position;
    float m_yaw;   // 左右の回転
    float m_pitch; // 上下の回転

    // カメラの移動速度
    float m_moveSpeed = 10.0f;
    float m_rotationSpeed = 0.005f;
};