#include "pch.h"
#include "EditorCamera.h"
#include "InputManager.h"

using namespace DirectX;

/*
 * @brief EditorCameraクラスのコンストラクタ
 * 
 * @return なし
 */
EditorCamera::EditorCamera()
    : m_position(0.0f, 5.0f, -10.0f), m_yaw(0.0f), m_pitch(0.0f)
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
        constexpr float pitchLimit = XM_PIDIV2 - 0.01f;
        if (m_pitch > pitchLimit) m_pitch = pitchLimit;
        if (m_pitch < -pitchLimit) m_pitch = -pitchLimit;
    }

    // マウス座標の更新
    prevMouseX = mouseState.x;
    prevMouseY = mouseState.y;

    // 現在の向きを計算
    XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR forward = XMVector3TransformCoord(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
    XMVECTOR right = XMVector3TransformCoord(XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), rotation);
    XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    XMVECTOR pos = XMLoadFloat3(&m_position);
    XMVECTOR moveDir = XMVectorZero();

    // 移動
    if (keyboardState.W) moveDir = XMVectorAdd(moveDir, forward);
    if (keyboardState.S) moveDir = XMVectorSubtract(moveDir, forward);
    if (keyboardState.D) moveDir = XMVectorAdd(moveDir, right);
    if (keyboardState.A) moveDir = XMVectorSubtract(moveDir, right);

    // 上下移動
    if (keyboardState.E) moveDir = XMVectorAdd(moveDir, up);
    if (keyboardState.Q) moveDir = XMVectorSubtract(moveDir, up);

    // シフトキーを押していると高速移動
    float speed = m_moveSpeed;
    if (keyboardState.LeftShift) speed *= 3.0f;

    // 移動ベクトルの正規化と適用
    if (!XMVector3Equal(moveDir, XMVectorZero()))
    {   
        // 移動方向を正規化して速度を適用
        moveDir = XMVector3Normalize(moveDir);
        pos = XMVectorAdd(pos, XMVectorScale(moveDir, speed * dt));
    }

    XMStoreFloat3(&m_position, pos);
}

/*
 * @brief ビュー行列を取得する
 * 
 * @return ビュー行列
 */
DirectX::XMMATRIX EditorCamera::GetViewMatrix() const
{
    // カメラの位置と向きを計算
    XMVECTOR pos = XMLoadFloat3(&m_position);
    XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR forward = XMVector3TransformCoord(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
    XMVECTOR target = XMVectorAdd(pos, forward);
    XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    // ビュー行列を作成
    return XMMatrixLookAtLH(pos, target, up);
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
    return XMMatrixPerspectiveFovLH(fov, aspectRatio, nearZ, farZ);
}

/*
 * @brief 指定した位置を注視するようにカメラを移動させる
 *
 * @param targetPos 注視する対象の位置
 * @param distance 対象からの距離
 */
void EditorCamera::FocusOn(const DirectX::XMFLOAT3& targetPos, float distance)
{
    // 向きは維持したまま、対象がちょうど正面に来る位置まで移動する
    XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_pitch, m_yaw, 0.0f);
    XMVECTOR forward = XMVector3TransformCoord(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
    XMVECTOR targetVec = XMLoadFloat3(&targetPos);
    XMVECTOR newPos = XMVectorSubtract(targetVec, XMVectorScale(forward, distance));

    // Y座標を固定して、対象の高さに合わせる
    XMStoreFloat3(&m_position, newPos);
}
