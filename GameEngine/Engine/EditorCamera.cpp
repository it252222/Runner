#include "pch.h"
#include "EditorCamera.h"
#include "InputManager.h"

using namespace DirectX;

EditorCamera::EditorCamera()
    : m_position(0.0f, 5.0f, -10.0f), m_yaw(0.0f), m_pitch(0.0f)
{}

void EditorCamera::Initialize(DirectX::XMFLOAT3 startPos)
{
    m_position = startPos;
    m_yaw = 0.0f;
    m_pitch = 0.0f;
}

void EditorCamera::Update(const DX::StepTimer& timer)
{
    float dt = static_cast<float>(timer.GetElapsedSeconds());
    auto mouseState = InputManager::GetInstance().GetMouseState();
    auto keyboardState = InputManager::GetInstance().GetKeyboardState();

    // マウス座標を記憶
    static int prevMouseX = mouseState.x;
    static int prevMouseY = mouseState.y;

    // ホイールを押している間だけ回転
    if (mouseState.middleButton)
    {
        float dx = static_cast<float>(mouseState.x - prevMouseX);
        float dy = static_cast<float>(mouseState.y - prevMouseY);

        m_yaw += dx * m_rotationSpeed;
        m_pitch += dy * m_rotationSpeed;

        // ピッチの制限
        constexpr float pitchLimit = XM_PIDIV2 - 0.01f;
        if (m_pitch > pitchLimit) m_pitch = pitchLimit;
        if (m_pitch < -pitchLimit) m_pitch = -pitchLimit;
    }

    prevMouseX = mouseState.x;
    prevMouseY = mouseState.y;

    // 現在の向きを計算
    XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR forward = XMVector3TransformCoord(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
    XMVECTOR right = XMVector3TransformCoord(XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), rotation);
    XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    XMVECTOR pos = XMLoadFloat3(&m_position);
    XMVECTOR moveDir = XMVectorZero();

    // WASDキーによる移動
    if (keyboardState.W) moveDir = XMVectorAdd(moveDir, forward);
    if (keyboardState.S) moveDir = XMVectorSubtract(moveDir, forward);
    if (keyboardState.D) moveDir = XMVectorAdd(moveDir, right);
    if (keyboardState.A) moveDir = XMVectorSubtract(moveDir, right);

    // Q/Eキーで上下移動
    if (keyboardState.E) moveDir = XMVectorAdd(moveDir, up);
    if (keyboardState.Q) moveDir = XMVectorSubtract(moveDir, up);

    // シフトキーを押していると高速移動
    float speed = m_moveSpeed;
    if (keyboardState.LeftShift) speed *= 3.0f;

    // 移動ベクトルの正規化と適用
    if (!XMVector3Equal(moveDir, XMVectorZero()))
    {
        moveDir = XMVector3Normalize(moveDir);
        pos = XMVectorAdd(pos, XMVectorScale(moveDir, speed * dt));
    }

    XMStoreFloat3(&m_position, pos);
}

DirectX::XMMATRIX EditorCamera::GetViewMatrix() const
{
    XMVECTOR pos = XMLoadFloat3(&m_position);
    XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR forward = XMVector3TransformCoord(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
    XMVECTOR target = XMVectorAdd(pos, forward);
    XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    return XMMatrixLookAtLH(pos, target, up);
}

DirectX::XMMATRIX EditorCamera::GetProjectionMatrix(float fov, float aspectRatio, float nearZ, float farZ) const
{
    return XMMatrixPerspectiveFovLH(fov, aspectRatio, nearZ, farZ);
}

void EditorCamera::FocusOn(const DirectX::XMFLOAT3& targetPos, float distance)
{
    // 向きは維持したまま、対象がちょうど正面に来る位置まで後退する
    XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR forward = XMVector3TransformCoord(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
    XMVECTOR targetVec = XMLoadFloat3(&targetPos);
    XMVECTOR newPos = XMVectorSubtract(targetVec, XMVectorScale(forward, distance));

    XMStoreFloat3(&m_position, newPos);
}
