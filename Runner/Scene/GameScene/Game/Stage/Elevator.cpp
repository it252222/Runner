#include "pch.h"
#include "Elevator.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include "../../../../AudioManager.h"
#include <Effects.h>

namespace
{
    // 3Dモデルファイルパス
    const wchar_t* MODEL_MAIN = L"Resources/Models/Elevator.cmo";
    const wchar_t* MODEL_LEFT = L"Resources/Models/Elevator_Left.cmo";
    const wchar_t* MODEL_RIGHT = L"Resources/Models/Elevator_Right.cmo";

    constexpr float RENDER_SCALE = 4.0f;
}

// ボタンのローカル座標定義
const DirectX::SimpleMath::Vector3 Elevator::BUTTON_LOCAL_POS(-2.0f, 1.5f, 0.5f);

Elevator::Elevator()
    : m_position(0.0f, 0.0f, 0.0f), m_buttonWorldPos(0.0f, 0.0f, 0.0f), m_rotationY(0.0f), m_state(State::Open),
      m_doorCloseProgress(0.0f), m_fadeAlpha(0.0f)
{
}

/**
 * @brief エレベーターのモデルや当たり判定を初期化する
 *
 * @param context ゲーム全体の共有データ
 * @param pos エレベーターのワールド座標
 * @param rotY エレベーターのY軸回転角度
 */
void Elevator::Initialize(GameContext& context, DirectX::SimpleMath::Vector3 pos, float rotY)
{
    m_position = pos;
    m_rotationY = rotY;
    m_hasFogCache = false;

    auto device = context.deviceResources.GetD3DDevice();

    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    // エレベーターのパーツの読み込み
    auto& rm = ResourceManager::GetInstance();
    m_elevatorModel = rm.GetModelCMO(device, MODEL_MAIN, fx);
    m_elevatorLeftDoor = rm.GetModelCMO(device, MODEL_LEFT, fx);
    m_elevatorRightDoor = rm.GetModelCMO(device, MODEL_RIGHT, fx);

    DirectX::SimpleMath::Matrix baseTransform =
        DirectX::SimpleMath::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_rotationY)) *
        DirectX::SimpleMath::Matrix::CreateTranslation(m_position);

    // ボタンのワールド座標を事前計算
    m_buttonWorldPos = DirectX::SimpleMath::Vector3::Transform(BUTTON_LOCAL_POS, baseTransform);

    // 当たり判定用ボックスの構築

    // 奥壁
    DirectX::BoundingOrientedBox backWall(
        DirectX::SimpleMath::Vector3(0.0f, WALL_CENTER_Y, -DOOR_CENTER_Z),
        DirectX::SimpleMath::Vector3(WALL_SIZE / 2.0f, WALL_SIZE / 2.0f, WALL_THICKNESS / 2.0f),
        DirectX::SimpleMath::Vector4(0, 0, 0, 1));
    backWall.Transform(m_backWallBox, baseTransform);

    // 左壁
    DirectX::BoundingOrientedBox leftWall(
        DirectX::SimpleMath::Vector3(-DOOR_CENTER_Z, WALL_CENTER_Y, 0.0f),
        DirectX::SimpleMath::Vector3(WALL_THICKNESS / 2.0f, WALL_SIZE / 2.0f, WALL_SIZE / 2.0f),
        DirectX::SimpleMath::Vector4(0, 0, 0, 1));
    leftWall.Transform(m_leftWallBox, baseTransform);

    // 右壁
    DirectX::BoundingOrientedBox rightWall(
        DirectX::SimpleMath::Vector3(DOOR_CENTER_Z, WALL_CENTER_Y, 0.0f),
        DirectX::SimpleMath::Vector3(WALL_THICKNESS / 2.0f, WALL_SIZE / 2.0f, WALL_SIZE / 2.0f),
        DirectX::SimpleMath::Vector4(0, 0, 0, 1));
    rightWall.Transform(m_rightWallBox, baseTransform);

    // ドア（Z = +DOOR_CENTER_Z 側に配置）
    DirectX::BoundingOrientedBox door(
        DirectX::SimpleMath::Vector3(0.0f, WALL_CENTER_Y, DOOR_CENTER_Z),
        DirectX::SimpleMath::Vector3(WALL_SIZE / 2.0f, WALL_SIZE / 2.0f, WALL_THICKNESS / 2.0f),
        DirectX::SimpleMath::Vector4(0, 0, 0, 1));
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
void Elevator::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // フォグ設定が変化した時だけ各モデルのエフェクトを更新
    bool fogChanged = !m_hasFogCache || (m_cachedFogEnabled != context.fogEnabled) ||
                      (m_cachedFogColor != context.fogColor) || (m_cachedFogStart != context.fogStart) ||
                      (m_cachedFogEnd != context.fogEnd);

    if (fogChanged)
    {
        auto applyFog = [&](const std::shared_ptr<DirectX::Model>& model)
        {
            if (!model)
                return;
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
        };

        applyFog(m_elevatorModel);
        applyFog(m_elevatorLeftDoor);
        applyFog(m_elevatorRightDoor);

        m_hasFogCache = true;
        m_cachedFogEnabled = context.fogEnabled;
        m_cachedFogColor = context.fogColor;
        m_cachedFogStart = context.fogStart;
        m_cachedFogEnd = context.fogEnd;
    }

    // 描画用のスケールと配置行列の合成
    DirectX::SimpleMath::Matrix scaleMat = DirectX::SimpleMath::Matrix::CreateScale(RENDER_SCALE);
    DirectX::SimpleMath::Matrix rotMat =
        DirectX::SimpleMath::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_rotationY));
    DirectX::SimpleMath::Matrix transMat = DirectX::SimpleMath::Matrix::CreateTranslation(m_position);
    DirectX::SimpleMath::Matrix renderTransform = scaleMat * rotMat * transMat;

    auto drawSetup = [&]() { deviceContext->RSSetState(context.commonStates.CullNone()); };

    // 本体の描画
    if (m_elevatorModel)
    {
        m_elevatorModel->Draw(deviceContext, context.commonStates, renderTransform, view, proj, false, drawSetup);
    }

    // ドアの開閉計算
    float openFactor = 1.0f - m_doorCloseProgress;
    float slideOffset = openFactor * (DOOR_SLIDE_DIST / 4.0f);

    // 左右のドアをそれぞれ逆方向にスライドさせて描画する
    if (m_elevatorLeftDoor)
    {
        DirectX::SimpleMath::Matrix leftDoor =
            DirectX::SimpleMath::Matrix::CreateTranslation(-slideOffset, 0.0f, 0.0f) * renderTransform;
        m_elevatorLeftDoor->Draw(deviceContext, context.commonStates, leftDoor, view, proj, false, drawSetup);
    }

    if (m_elevatorRightDoor)
    {
        DirectX::SimpleMath::Matrix rightDoor =
            DirectX::SimpleMath::Matrix::CreateTranslation(slideOffset, 0.0f, 0.0f) * renderTransform;
        m_elevatorRightDoor->Draw(deviceContext, context.commonStates, rightDoor, view, proj, false, drawSetup);
    }
}

/**
 * @brief 3D空間上のボタンのワールド座標を取得する
 *
 * @return ボタンの中心座標
 */
DirectX::SimpleMath::Vector3 Elevator::GetButtonWorldPosition() const
{
    return m_buttonWorldPos;
}

/**
 * @brief カメラがエレベーターのボタンを捉えているか判定する
 *
 * @param cameraPos カメラのワールド座標
 * @param cameraForward カメラの前方ベクトル
 *
 * @return ボタンを視認できる距離と角度であれば true
 */
bool Elevator::IsLookingAtButton(const DirectX::SimpleMath::Vector3& cameraPos,
                                 const DirectX::SimpleMath::Vector3& cameraForward) const
{
    if (m_state != State::Open)
        return false;

    DirectX::SimpleMath::Vector3 toButton = m_buttonWorldPos - cameraPos;
    float distSq = toButton.LengthSquared();

    if (distSq > INTERACT_MAX_DIST * INTERACT_MAX_DIST)
        return false; // 遠すぎる場合は無効

    if (distSq <= 1e-6f)
        return true;

    float invDist = 1.0f / std::sqrt(distSq);
    float dot = (toButton.x * cameraForward.x + toButton.y * cameraForward.y + toButton.z * cameraForward.z) * invDist;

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
bool Elevator::TryInteract(const DirectX::SimpleMath::Vector3& cameraPos,
                           const DirectX::SimpleMath::Vector3& cameraForward)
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
    DirectX::XMVECTOR vStart = DirectX::XMLoadFloat3(&start);
    DirectX::XMVECTOR vDir = DirectX::XMVectorSubtract(DirectX::XMLoadFloat3(&end), vStart);
    float lengthSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(vDir));

    if (lengthSq <= 1e-8f)
        return false;

    float length = std::sqrt(lengthSq);
    DirectX::XMVECTOR vDirNorm = DirectX::XMVectorScale(vDir, 1.0f / length);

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