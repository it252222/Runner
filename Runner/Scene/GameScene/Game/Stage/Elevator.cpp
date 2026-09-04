#include "pch.h"
#include "Elevator.h"

using namespace DirectX;
using namespace DirectX::SimpleMath;

/**
 * @brief コンストラクタ。
 */
Elevator::Elevator() : m_rotationY(0.0f), m_state(State::Open), m_doorCloseProgress(0.0f), m_fadeAlpha(0.0f)
{
}

/**
 * @brief エレベーターのモデルや当たり判定を初期化します。
 * @param context ゲーム全体の共有データ
 * @param pos エレベーターのワールド座標（中心）
 * @param rotY エレベーターのY軸回転角度（度数法）
 */
void Elevator::Initialize(GameContext& context, Vector3 pos, float rotY)
{
    m_position = pos;
    m_rotationY = rotY;

    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    m_wallShape = GeometricPrimitive::CreateBox(deviceContext, XMFLOAT3(1.0f, 1.0f, 1.0f));
    m_doorShape = GeometricPrimitive::CreateBox(deviceContext, XMFLOAT3(1.0f, 1.0f, 1.0f));
    m_buttonShape = GeometricPrimitive::CreateBox(deviceContext, XMFLOAT3(BUTTON_SIZE, BUTTON_SIZE, BUTTON_SIZE));

    m_effect = std::make_unique<BasicEffect>(device);
    m_effect->SetLightingEnabled(true);
    m_effect->EnableDefaultLighting();
    m_effect->SetDiffuseColor(XMVectorSet(0.6f, 0.6f, 0.6f, 1.0f));
    m_effect->SetAmbientLightColor(XMVectorSet(0.4f, 0.4f, 0.4f, 1.0f));

    m_buttonEffect = std::make_unique<BasicEffect>(device);
    m_buttonEffect->SetLightingEnabled(false);
    m_buttonEffect->SetDiffuseColor(XMVectorSet(1.0f, 0.8f, 0.0f, 1.0f));

    const void* shaderByteCode;
    size_t byteCodeLength;
    m_effect->GetVertexShaderBytecode(&shaderByteCode, &byteCodeLength);
    device->CreateInputLayout(GeometricPrimitive::VertexType::InputElements,
                              GeometricPrimitive::VertexType::InputElementCount, shaderByteCode, byteCodeLength,
                              m_inputLayout.GetAddressOf());

    Matrix baseTransform =
        Matrix::CreateRotationY(XMConvertToRadians(m_rotationY)) * Matrix::CreateTranslation(m_position);

    // 当たり判定用ボックスの構築
    BoundingOrientedBox backWall(XMFLOAT3(0.0f, WALL_CENTER_Y, -DOOR_CENTER_Z),
                                 XMFLOAT3(WALL_SIZE / 2.0f, WALL_SIZE / 2.0f, WALL_THICKNESS / 2.0f),
                                 XMFLOAT4(0, 0, 0, 1));
    backWall.Transform(m_backWallBox, baseTransform);

    BoundingOrientedBox leftWall(XMFLOAT3(-DOOR_CENTER_Z, WALL_CENTER_Y, 0.0f),
                                 XMFLOAT3(WALL_THICKNESS / 2.0f, WALL_SIZE / 2.0f, WALL_SIZE / 2.0f),
                                 XMFLOAT4(0, 0, 0, 1));
    leftWall.Transform(m_leftWallBox, baseTransform);

    BoundingOrientedBox rightWall(XMFLOAT3(DOOR_CENTER_Z, WALL_CENTER_Y, 0.0f),
                                  XMFLOAT3(WALL_THICKNESS / 2.0f, WALL_SIZE / 2.0f, WALL_SIZE / 2.0f),
                                  XMFLOAT4(0, 0, 0, 1));
    rightWall.Transform(m_rightWallBox, baseTransform);

    BoundingOrientedBox door(XMFLOAT3(0.0f, WALL_CENTER_Y, DOOR_CENTER_Z),
                             XMFLOAT3(WALL_SIZE / 2.0f, WALL_SIZE / 2.0f, WALL_THICKNESS / 2.0f), XMFLOAT4(0, 0, 0, 1));
    door.Transform(m_doorBox, baseTransform);
}

/**
 * @brief エレベーターの状態（ドアの開閉や暗転）を更新します。
 * @param dt 前フレームからの経過時間（秒）
 */
void Elevator::Update(float dt)
{
    if (m_state == State::Closing)
    {
        m_doorCloseProgress += dt * DOOR_CLOSE_SPEED;
        if (m_doorCloseProgress >= 1.0f)
        {
            m_doorCloseProgress = 1.0f;
            m_state = State::Fading;
        }
    }
    else if (m_state == State::Fading)
    {
        m_fadeAlpha += dt * FADE_SPEED;
    }
}

/**
 * @brief エレベーターの3Dモデルを描画します。
 * @param context ゲーム全体の共有データ
 * @param view ビュー行列
 * @param proj プロジェクション行列
 */
void Elevator::Render(GameContext& context, CXMMATRIX view, CXMMATRIX proj)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    deviceContext->IASetInputLayout(m_inputLayout.Get());

    m_effect->SetView(view);
    m_effect->SetProjection(proj);
    m_buttonEffect->SetView(view);
    m_buttonEffect->SetProjection(proj);

    auto setCustomState = [&]() { deviceContext->RSSetState(context.commonStates.CullNone()); };

    Matrix baseTransform =
        Matrix::CreateRotationY(XMConvertToRadians(m_rotationY)) * Matrix::CreateTranslation(m_position);

    Matrix backWall = Matrix::CreateScale(WALL_SIZE, WALL_SIZE, WALL_THICKNESS) *
                      Matrix::CreateTranslation(0.0f, WALL_CENTER_Y, -DOOR_CENTER_Z) * baseTransform;
    m_effect->SetWorld(backWall);
    m_wallShape->Draw(m_effect.get(), m_inputLayout.Get(), false, false, setCustomState);

    Matrix leftWall = Matrix::CreateScale(WALL_THICKNESS, WALL_SIZE, WALL_SIZE) *
                      Matrix::CreateTranslation(-DOOR_CENTER_Z, WALL_CENTER_Y, 0.0f) * baseTransform;
    m_effect->SetWorld(leftWall);
    m_wallShape->Draw(m_effect.get(), m_inputLayout.Get(), false, false, setCustomState);

    Matrix rightWall = Matrix::CreateScale(WALL_THICKNESS, WALL_SIZE, WALL_SIZE) *
                       Matrix::CreateTranslation(DOOR_CENTER_Z, WALL_CENTER_Y, 0.0f) * baseTransform;
    m_effect->SetWorld(rightWall);
    m_wallShape->Draw(m_effect.get(), m_inputLayout.Get(), false, false, setCustomState);

    float doorOffset = 1.0f - m_doorCloseProgress;
    Matrix leftDoor = Matrix::CreateScale(DOOR_WIDTH, DOOR_HEIGHT, WALL_THICKNESS) *
                      Matrix::CreateTranslation(-1.0f - doorOffset * DOOR_SLIDE_DIST, WALL_CENTER_Y, DOOR_CENTER_Z) *
                      baseTransform;
    m_effect->SetWorld(leftDoor);
    m_doorShape->Draw(m_effect.get(), m_inputLayout.Get(), false, false, setCustomState);

    Matrix rightDoor = Matrix::CreateScale(DOOR_WIDTH, DOOR_HEIGHT, WALL_THICKNESS) *
                       Matrix::CreateTranslation(1.0f + doorOffset * DOOR_SLIDE_DIST, WALL_CENTER_Y, DOOR_CENTER_Z) *
                       baseTransform;
    m_effect->SetWorld(rightDoor);
    m_doorShape->Draw(m_effect.get(), m_inputLayout.Get(), false, false, setCustomState);

    Matrix buttonWorld = Matrix::CreateTranslation(BUTTON_POS_X, BUTTON_POS_Y, BUTTON_POS_Z) * baseTransform;
    m_buttonEffect->SetWorld(buttonWorld);
    m_buttonShape->Draw(m_buttonEffect.get(), m_inputLayout.Get(), false, false, setCustomState);
}

/**
 * @brief 3D空間上のボタンのワールド座標を取得します。
 * @return ボタンの中心座標
 */
Vector3 Elevator::GetButtonWorldPosition() const
{
    Matrix baseTransform =
        Matrix::CreateRotationY(XMConvertToRadians(m_rotationY)) * Matrix::CreateTranslation(m_position);
    return Vector3::Transform(Vector3(BUTTON_POS_X, BUTTON_POS_Y, BUTTON_POS_Z), baseTransform);
}

/**
 * @brief カメラ（プレイヤーの視点）がエレベーターのボタンを捉えているか判定します。
 * @param cameraPos カメラのワールド座標
 * @param cameraForward カメラの前方ベクトル
 * @return ボタンを視認できる距離と角度であれば true を返します。
 */
bool Elevator::IsLookingAtButton(const Vector3& cameraPos, const Vector3& cameraForward) const
{
    if (m_state != State::Open)
        return false;

    Vector3 buttonPos = GetButtonWorldPosition();
    Vector3 toButton = buttonPos - cameraPos;
    float dist = toButton.Length();

    if (dist > INTERACT_MAX_DIST)
        return false;

    toButton.Normalize();
    float dot = toButton.Dot(cameraForward);

    return (dot > INTERACT_DOT_THRESHOLD);
}

/**
 * @brief エレベーターのボタンにインタラクト（操作）を試みます。
 * @param cameraPos カメラのワールド座標
 * @param cameraForward カメラの前方ベクトル
 * @return 操作に成功し、ドアが閉まり始めた場合は true を返します。
 */
bool Elevator::TryInteract(const Vector3& cameraPos, const Vector3& cameraForward)
{
    if (IsLookingAtButton(cameraPos, cameraForward))
    {
        m_state = State::Closing;
        return true;
    }
    return false;
}

/**
 * @brief プレイヤーや敵がエレベーターの壁やドアをすり抜けないように判定します。
 * @param playerSphere 判定対象の境界球
 * @return 衝突している場合は true を返します。
 */
bool Elevator::CheckCollision(const DirectX::BoundingSphere& playerSphere) const
{
    float footY = playerSphere.Center.y - playerSphere.Radius;
    float headY = playerSphere.Center.y + playerSphere.Radius;

    float wallTopY = m_position.y + WALL_SIZE;
    float wallBottomY = m_position.y;

    if (wallTopY <= footY + 0.4f)
        return false;
    if (wallBottomY >= headY - 0.2f)
        return false;

    if (m_backWallBox.Intersects(playerSphere))
        return true;
    if (m_leftWallBox.Intersects(playerSphere))
        return true;
    if (m_rightWallBox.Intersects(playerSphere))
        return true;

    if (m_state != State::Open)
    {
        if (m_doorBox.Intersects(playerSphere))
            return true;
    }

    return false;
}

/**
 * @brief 指定した線分がエレベーターの壁やドアで遮られるかを判定します（視線判定用）。
 * @param start 線分の始点
 * @param end 線分の終点
 * @return 遮られている場合は true を返します。
 */
bool Elevator::RayCast(const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end) const
{
    XMVECTOR vStart = XMLoadFloat3(&start);
    XMVECTOR vDir = XMVectorSubtract(XMLoadFloat3(&end), vStart);
    float length = XMVectorGetX(XMVector3Length(vDir));

    if (length <= 0.0001f)
        return false;
    XMVECTOR vDirNorm = XMVectorDivide(vDir, XMVectorReplicate(length));

    float dist = 0.0f;
    if (m_backWallBox.Intersects(vStart, vDirNorm, dist) && dist < length)
        return true;
    if (m_leftWallBox.Intersects(vStart, vDirNorm, dist) && dist < length)
        return true;
    if (m_rightWallBox.Intersects(vStart, vDirNorm, dist) && dist < length)
        return true;

    if (m_state != State::Open)
    {
        if (m_doorBox.Intersects(vStart, vDirNorm, dist) && dist < length)
            return true;
    }

    return false;
}