#include "pch.h"
#include "EditorCamera.h"
#include "InputManager.h"

EditorCamera::EditorCamera() : m_position(0.0f, 5.0f, -10.0f), m_yaw(0.0f), m_pitch(0.0f)
{
}

/*
 * @brief EditorCameraクラスの初期化
 *
 * @param startPos カメラの初期位置
 *
 * @return なし
 */
void EditorCamera::Initialize(DirectX::XMFLOAT3 startPos)
{
    // 初期位置を設定
    m_position = startPos;
    m_yaw = 0.0f;
    m_pitch = 0.0f;
}

/*
 * @brief EditorCameraクラスの更新処理
 *
 * @param timer ステップタイマー
 *
 * @return なし
 */
void EditorCamera::Update(const DX::StepTimer& timer)
{
    // 経過時間を取得
    float dt = static_cast<float>(timer.GetElapsedSeconds());
    // 入力状態を取得
    auto mouseState = InputManager::GetInstance().GetMouseState();
    auto keyboardState = InputManager::GetInstance().GetKeyboardState();

    // マウス座標を記憶
    static int prevMouseX = mouseState.x;
    static int prevMouseY = mouseState.y;

    // ホイールを押している間だけ視点の回転を行う
    if (mouseState.middleButton)
    {
        // マウスの移動量を計算
        float dx = static_cast<float>(mouseState.x - prevMouseX);
        float dy = static_cast<float>(mouseState.y - prevMouseY);

        // 回転速度を適用
        m_yaw += dx * m_rotationSpeed;
        m_pitch += dy * m_rotationSpeed;

        // ピッチの制限
        constexpr float pitchLimit = DirectX::XM_PIDIV2 - 0.01f;
        if (m_pitch > pitchLimit)
            {
                m_pitch = pitchLimit;
            }
        if (m_pitch < -pitchLimit)
            {
                m_pitch = -pitchLimit;
            }
    }

    // マウス座標の更新
    prevMouseX = mouseState.x;
    prevMouseY = mouseState.y;

    // 移動入力がない場合は計算をスキップ
    if (!keyboardState.W && !keyboardState.S && !keyboardState.D && !keyboardState.A && !keyboardState.E &&
        !keyboardState.Q)
    {
        return;
    }

    // 現在の向きを計算
    DirectX::XMVECTOR forward = GetForwardVector();
    DirectX::XMVECTOR up = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
    DirectX::XMVECTOR right = DirectX::XMVector3Normalize(DirectX::XMVector3Cross(up, forward));

    DirectX::XMVECTOR pos = DirectX::XMLoadFloat3(&m_position);
    DirectX::XMVECTOR moveDir = DirectX::XMVectorZero();

    // 移動
    if (keyboardState.W)
    {
        moveDir = DirectX::XMVectorAdd(moveDir, forward);
    }
    if (keyboardState.S)
    {
        moveDir = DirectX::XMVectorSubtract(moveDir, forward);
    }
    if (keyboardState.D)
    {
        moveDir = DirectX::XMVectorAdd(moveDir, right);
    }
    if (keyboardState.A)
    {
        moveDir = DirectX::XMVectorSubtract(moveDir, right);
    }

    // 上下移動
    if (keyboardState.E)
        {
            moveDir = DirectX::XMVectorAdd(moveDir, up);
        }
    if (keyboardState.Q)
        {
            moveDir = DirectX::XMVectorSubtract(moveDir, up);
        }

    // シフトキーを押していると高速移動
    float speed = m_moveSpeed;
    if (keyboardState.LeftShift)
        speed *= 3.0f;

    // 移動ベクトルの正規化と適用
    if (!DirectX::XMVector3Equal(moveDir, DirectX::XMVectorZero()))
    {
        // 移動方向を正規化して速度を適用
        moveDir = DirectX::XMVector3Normalize(moveDir);
        pos = DirectX::XMVectorAdd(pos, DirectX::XMVectorScale(moveDir, speed * dt));
        DirectX::XMStoreFloat3(&m_position, pos);
    }
}

/*
 * @brief ビュー行列を取得する
 *
 * @return ビュー行列
 */
DirectX::XMMATRIX EditorCamera::GetViewMatrix() const
{
    // カメラの位置と向きを計算
    DirectX::XMVECTOR pos = XMLoadFloat3(&m_position);
    DirectX::XMVECTOR forward = GetForwardVector();
    DirectX::XMVECTOR target = DirectX::XMVectorAdd(pos, forward);
    DirectX::XMVECTOR up = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    // ビュー行列を作成
    return DirectX::XMMatrixLookAtLH(pos, target, up);
}

/*
 * @brief プロジェクション行列を取得する
 *
 * @param fov 視野角
 * @param aspectRatio アスペクト比
 * @param nearZ 近平面
 * @param farZ 遠平面
 */
DirectX::XMMATRIX EditorCamera::GetProjectionMatrix(float fov, float aspectRatio, float nearZ, float farZ) const
{
    return DirectX::XMMatrixPerspectiveFovLH(fov, aspectRatio, nearZ, farZ);
}

/*
 * @brief 指定した位置を注視するようにカメラを移動させる
 *
 * @param targetPos 注視する対象の位置
 * @param distance 対象からの距離
 */
void EditorCamera::FocusOn(const DirectX::XMFLOAT3& targetPos, float distance)
{
    DirectX::XMVECTOR forward = GetForwardVector();
    DirectX::XMVECTOR targetVec = XMLoadFloat3(&targetPos);
    DirectX::XMVECTOR newPos = DirectX::XMVectorSubtract(targetVec, DirectX::XMVectorScale(forward, distance));

    XMStoreFloat3(&m_position, newPos);
}

/*
 * @brief カメラの前方向ベクトルを取得する
 *
 * @return 前方向ベクトル
 */
DirectX::XMVECTOR EditorCamera::GetForwardVector() const
{
    DirectX::XMMATRIX rotation = DirectX::XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    return XMVector3TransformCoord(DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
}