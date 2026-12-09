#pragma once

#include <DirectXMath.h>
#include "StepTimer.h"

// エディタ専用の自由に動かせるカメラ
class EditorCamera
{
public:
    EditorCamera();

    // カメラの初期化
    void Initialize(DirectX::XMFLOAT3 startPos);
    // カメラの更新
    void Update(const DX::StepTimer& timer);

    // ビュー行列とプロジェクション行列の取得
    DirectX::XMMATRIX GetViewMatrix() const;
    DirectX::XMMATRIX GetProjectionMatrix(float fov, float aspectRatio, float nearZ, float farZ) const;
    DirectX::XMFLOAT3 GetPosition() const
    {
        return m_position;
    }

    // 指定した位置を注視するようにカメラを移動させる
    void FocusOn(const DirectX::XMFLOAT3& targetPos, float distance = 3.0f);

private:
    DirectX::XMVECTOR GetForwardVector() const;

    DirectX::XMFLOAT3 m_position; // カメラの位置
    float m_yaw;                  // 左右の回転
    float m_pitch;                // 上下の回転

    // カメラのステータス
    float m_moveSpeed = 10.0f;
    float m_rotationSpeed = 0.005f;
};