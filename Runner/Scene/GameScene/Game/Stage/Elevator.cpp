#include "pch.h"
#include "Elevator.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include "../../../../AudioManager.h"
#include <Effects.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace
{
    // 3Dモデルファイルパス
    const wchar_t* MODEL_MAIN = L"Resources/Models/Elevator.cmo";
    const wchar_t* MODEL_LEFT = L"Resources/Models/Elevator_Left.cmo";
    const wchar_t* MODEL_RIGHT = L"Resources/Models/Elevator_Right.cmo";

    constexpr float RENDER_SCALE = 4.0f;
}

// ボタンのローカル座標定義
const Vector3 Elevator::BUTTON_LOCAL_POS(-2.0f, 1.5f, 0.5f);

inline std::wstring ToWString(const std::string& str)
{
    if (str.empty())
        return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}
Elevator::Elevator() : m_rotationY(0.0f), m_state(State::Open), m_doorCloseProgress(0.0f), m_fadeAlpha(0.0f)
{
}

/**
 * @brief エレベーターのモデルや当たり判定を初期化する
 *
 * @param context ゲーム全体の共有データ
 * @param pos エレベーターのワールド座標
 * @param rotY エレベーターのY軸回転角度
 */
void Elevator::Initialize(GameContext& context, Vector3 pos, float rotY)
{
    m_position = pos;
    m_rotationY = rotY;

    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    // エレベーターのパーツの読み込み
    auto& rm = ResourceManager::GetInstance();
    m_elevatorModel = rm.GetModelCMO(device, MODEL_MAIN, fx);
    m_elevatorLeftDoor = rm.GetModelCMO(device, MODEL_LEFT, fx);
    m_elevatorRightDoor = rm.GetModelCMO(device, MODEL_RIGHT, fx);

    Matrix baseTransform =
        Matrix::CreateRotationY(XMConvertToRadians(m_rotationY)) * Matrix::CreateTranslation(m_position);

    // 当たり判定用ボックスの構築

    // 奥壁
    BoundingOrientedBox backWall(XMFLOAT3(0.0f, WALL_CENTER_Y, -DOOR_CENTER_Z),
                                 XMFLOAT3(WALL_SIZE / 2.0f, WALL_SIZE / 2.0f, WALL_THICKNESS / 2.0f),
                                 XMFLOAT4(0, 0, 0, 1));
    backWall.Transform(m_backWallBox, baseTransform);

    // 左壁
    BoundingOrientedBox leftWall(XMFLOAT3(-DOOR_CENTER_Z, WALL_CENTER_Y, 0.0f),
                                 XMFLOAT3(WALL_THICKNESS / 2.0f, WALL_SIZE / 2.0f, WALL_SIZE / 2.0f),
                                 XMFLOAT4(0, 0, 0, 1));
    leftWall.Transform(m_leftWallBox, baseTransform);

    // 右壁
    BoundingOrientedBox rightWall(XMFLOAT3(DOOR_CENTER_Z, WALL_CENTER_Y, 0.0f),
                                  XMFLOAT3(WALL_THICKNESS / 2.0f, WALL_SIZE / 2.0f, WALL_SIZE / 2.0f),
                                  XMFLOAT4(0, 0, 0, 1));
    rightWall.Transform(m_rightWallBox, baseTransform);

    // ドア（Z = +DOOR_CENTER_Z 側に配置）
    BoundingOrientedBox door(XMFLOAT3(0.0f, WALL_CENTER_Y, DOOR_CENTER_Z),
                             XMFLOAT3(WALL_SIZE / 2.0f, WALL_SIZE / 2.0f, WALL_THICKNESS / 2.0f), XMFLOAT4(0, 0, 0, 1));
    door.Transform(m_doorBox, baseTransform);
}

/**
 * @brief エレベーターの状態を更新する
 *
 * @param dt 前フレームからの経過時間
 */
void Elevator::Update(float dt)
{
    if (m_state == State::Closing)
    {
        // ドアが閉まるアニメーションを進行
        m_doorCloseProgress += dt * DOOR_CLOSE_SPEED;
        if (m_doorCloseProgress >= 1.0f)
        {
            m_doorCloseProgress = 1.0f;
            m_state = State::Fading; // 閉まりきったら暗転フェーズへ移行
        }
    }
    else if (m_state == State::Fading)
    {
        // 画面の暗転アニメーションを進行
        m_fadeAlpha += dt * FADE_SPEED;
    }
}

/**
 * @brief エレベーターの3Dモデルを描画する
 *
 * @param context ゲーム全体の共有データ
 * @param view ビュー行列
 * @param proj プロジェクション行列
 */
void Elevator::Render(GameContext& context, CXMMATRIX view, CXMMATRIX proj)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // 描画用のスケールと配置行列の合成
    Matrix scaleMat = Matrix::CreateScale(RENDER_SCALE);
    Matrix rotMat = Matrix::CreateRotationY(XMConvertToRadians(m_rotationY));
    Matrix transMat = Matrix::CreateTranslation(m_position);
    Matrix renderTransform = scaleMat * rotMat * transMat;

    // 描画処理の共通関数
    auto drawModel = [&](std::shared_ptr<DirectX::Model>& model, const Matrix& world)
    {
        if (model)
        {
            // Fog設定をモデルのエフェクトへ反映
            model->UpdateEffects(
                [&](DirectX::IEffect* effect)
                {
                    if (auto* fogEffect = dynamic_cast<DirectX::IEffectFog*>(effect))
                    {
                        fogEffect->SetFogEnabled(context.fogEnabled);
                        fogEffect->SetFogColor(context.fogColor);
                        fogEffect->SetFogStart(context.fogStart);
                        fogEffect->SetFogEnd(context.fogEnd);
                    }
                });

            model->Draw(deviceContext, context.commonStates, world, view, proj, false,
                        [&]() { deviceContext->RSSetState(context.commonStates.CullNone()); });
        }
    };

    // 本体の描画
    drawModel(m_elevatorModel, renderTransform);

    // ドアの開閉計算
    float openFactor = 1.0f - m_doorCloseProgress;

    // 左右のドアをそれぞれ逆方向にスライドさせて描画する
    Matrix leftDoor = Matrix::CreateTranslation(-openFactor * (DOOR_SLIDE_DIST / 4.0f), 0.0f, 0.0f) * renderTransform;
    drawModel(m_elevatorLeftDoor, leftDoor);

    Matrix rightDoor = Matrix::CreateTranslation(openFactor * (DOOR_SLIDE_DIST / 4.0f), 0.0f, 0.0f) * renderTransform;
    drawModel(m_elevatorRightDoor, rightDoor);
}

/**
 * @brief 3D空間上のボタンのワールド座標を取得する
 *
 * @return ボタンの中心座標
 */
Vector3 Elevator::GetButtonWorldPosition() const
{
    Matrix rotMat = Matrix::CreateRotationY(XMConvertToRadians(m_rotationY));
    Matrix transMat = Matrix::CreateTranslation(m_position);
    Matrix baseTransform = rotMat * transMat;

    return Vector3::Transform(Vector3(BUTTON_LOCAL_POS), baseTransform);
}

/**
 * @brief カメラがエレベーターのボタンを捉えているか判定する
 *
 * @param cameraPos カメラのワールド座標
 * @param cameraForward カメラの前方ベクトル
 *
 * @return ボタンを視認できる距離と角度であれば true
 */
bool Elevator::IsLookingAtButton(const Vector3& cameraPos, const Vector3& cameraForward) const
{
    if (m_state != State::Open)
        return false;

    Vector3 buttonPos = GetButtonWorldPosition();
    Vector3 toButton = buttonPos - cameraPos;
    float dist = toButton.Length();

    if (dist > INTERACT_MAX_DIST)
        return false; // 遠すぎる場合は無効

    toButton.Normalize();
    float dot = toButton.Dot(cameraForward);

    return (dot > INTERACT_DOT_THRESHOLD);
}

/**
 * @brief エレベーターのボタンにインタラクトする
 *
 * @param cameraPos カメラのワールド座標
 * @param cameraForward カメラの前方ベクトル
 *
 * @return 操作に成功した場合は true
 */
bool Elevator::TryInteract(const Vector3& cameraPos, const Vector3& cameraForward)
{
    if (IsLookingAtButton(cameraPos, cameraForward))
    {
        m_state = State::Closing;
        try
        {
            AudioManager::GetInstance().PlaySE(L"Resources/Sounds/Elevator.wav", 1.0f);
        }
        catch (...)
        {
        }
        return true;
    }
    return false;
}

/**
 * @brief プレイヤーや敵がエレベーターの壁やドアをすり抜けないように判定する
 *
 * @param playerSphere 判定対象の境界球
 *
 * @return 衝突している場合は true
 */
bool Elevator::CheckCollision(const DirectX::BoundingSphere& playerSphere) const
{
    float footY = playerSphere.Center.y - playerSphere.Radius;
    float headY = playerSphere.Center.y + playerSphere.Radius;

    float wallTopY = m_position.y + WALL_SIZE;
    float wallBottomY = m_position.y;

    // 上下の高さを外れている場合は判定をスキップ
    if (wallTopY <= footY + 0.4f)
        return false;
    if (wallBottomY >= headY - 0.2f)
        return false;

    // 左右と奥の壁の衝突判定
    if (m_backWallBox.Intersects(playerSphere))
        return true;
    if (m_leftWallBox.Intersects(playerSphere))
        return true;
    if (m_rightWallBox.Intersects(playerSphere))
        return true;

    // ドアが閉まっているの場合は入口も壁として扱う
    if (m_state != State::Open)
    {
        if (m_doorBox.Intersects(playerSphere))
            return true;
    }

    return false;
}

/**
 * @brief 指定した線分がエレベーターの壁やドアで遮られるかを判定する
 *
 * @param start 線分の始点
 * @param end 線分の終点
 *
 * @return 遮られている場合は true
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
    // 3方向の固定壁へのレイキャスト
    if (m_backWallBox.Intersects(vStart, vDirNorm, dist) && dist < length)
        return true;
    if (m_leftWallBox.Intersects(vStart, vDirNorm, dist) && dist < length)
        return true;
    if (m_rightWallBox.Intersects(vStart, vDirNorm, dist) && dist < length)
        return true;

    // ドア閉鎖中の視線遮蔽
    if (m_state != State::Open)
    {
        if (m_doorBox.Intersects(vStart, vDirNorm, dist) && dist < length)
            return true;
    }

    return false;
}