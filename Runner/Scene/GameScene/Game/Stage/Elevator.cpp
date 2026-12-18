#include "pch.h"
#include "Elevator.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include "../../../../AudioManager.h"
#include <d3dcompiler.h>
#include <Effects.h>
#pragma comment(lib, "d3dcompiler.lib")

namespace
{
    // 3Dモデルファイルパス
    const wchar_t* MODEL_MAIN = L"Resources/Models/Elevator.cmo";
    const wchar_t* MODEL_LEFT = L"Resources/Models/Elevator_Left.cmo";
    const wchar_t* MODEL_RIGHT = L"Resources/Models/Elevator_Right.cmo";

    // カスタムシェーダーファイルのパス
    const wchar_t* VS_SHADER_PATH = L"Resources/Shaders/ObjectVS.cso";
    const wchar_t* PS_SHADER_PATH = L"Resources/Shaders/ObjectPS.cso";

    // マテリアルのデフォルト値
    constexpr float DEFAULT_METALLIC = 0.2f;
    constexpr float DEFAULT_SMOOTHNESS = 0.3f;
    constexpr float DEFAULT_LIGHT_INTENSITY = 1.0f;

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

    // テクスチャを貼る場合はここで読み込む
    m_texture.Reset();

    // ライト反映用のカスタムシェーダーと定数バッファを準備
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;

    if (SUCCEEDED(D3DReadFileToBlob(VS_SHADER_PATH, vsBlob.GetAddressOf())) && !m_vertexShader)
    {
        device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                                   m_vertexShader.GetAddressOf());
    }

    if (SUCCEEDED(D3DReadFileToBlob(PS_SHADER_PATH, psBlob.GetAddressOf())) && !m_pixelShader)
    {
        device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                                  m_pixelShader.GetAddressOf());
    }

    if (vsBlob && !m_inputLayout)
    {
        // MeshRendererComponent と同じCMO向け頂点レイアウトを定義
        const D3D11_INPUT_ELEMENT_DESC manualLayout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
             0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
             0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0}};

        device->CreateInputLayout(manualLayout, 5, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                                  m_inputLayout.GetAddressOf());
    }

    // 定数バッファの作成
    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    // トランスフォーム用バッファ
    if (!m_transformBuffer)
    {
        desc.ByteWidth = sizeof(TransformBufferData);
        device->CreateBuffer(&desc, nullptr, m_transformBuffer.GetAddressOf());
    }

    // ライト用バッファ
    if (!m_lightBuffer)
    {
        desc.ByteWidth = sizeof(LightBufferData);
        device->CreateBuffer(&desc, nullptr, m_lightBuffer.GetAddressOf());
    }

    // マテリアル用バッファ
    if (!m_materialBuffer)
    {
        MaterialBuffer mat = {};
        mat.metallic = DEFAULT_METALLIC;
        mat.smoothness = DEFAULT_SMOOTHNESS;
        mat.lightIntensity = DEFAULT_LIGHT_INTENSITY;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = &mat;

        desc.ByteWidth = sizeof(MaterialBuffer);
        device->CreateBuffer(&desc, &initData, m_materialBuffer.GetAddressOf());
    }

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

    // 描画用のスケールと配置行列の合成
    DirectX::SimpleMath::Matrix scaleMat = DirectX::SimpleMath::Matrix::CreateScale(RENDER_SCALE);
    DirectX::SimpleMath::Matrix rotMat =
        DirectX::SimpleMath::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_rotationY));
    DirectX::SimpleMath::Matrix transMat = DirectX::SimpleMath::Matrix::CreateTranslation(m_position);
    DirectX::SimpleMath::Matrix renderTransform = scaleMat * rotMat * transMat;

    // ドアの開閉計算
    float openFactor = 1.0f - m_doorCloseProgress;
    float slideOffset = openFactor * (DOOR_SLIDE_DIST / 4.0f);
    DirectX::SimpleMath::Matrix leftDoor =
        DirectX::SimpleMath::Matrix::CreateTranslation(-slideOffset, 0.0f, 0.0f) * renderTransform;
    DirectX::SimpleMath::Matrix rightDoor =
        DirectX::SimpleMath::Matrix::CreateTranslation(slideOffset, 0.0f, 0.0f) * renderTransform;

    const bool useCustomShader =
        (m_vertexShader && m_pixelShader && m_inputLayout && m_transformBuffer && m_lightBuffer && m_materialBuffer);

    if (useCustomShader)
    {
        // ライト・フォグ情報を定数バッファへ更新
        deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &context.currentLightData, 0, 0);

        // 個別テクスチャが未設定の場合は白テクスチャをベースカラーとして使用
        auto whiteTex = ResourceManager::GetInstance().GetWhiteTexture(context.deviceResources.GetD3DDevice());
        ID3D11ShaderResourceView* texToUse = m_texture ? m_texture.Get() : whiteTex.Get();

        auto drawWithCustomShader =
            [&](const std::shared_ptr<DirectX::Model>& model, const DirectX::SimpleMath::Matrix& world)
        {
            if (!model)
                return;

            // 各パーツのワールド行列を転置して定数バッファを更新
            TransformBufferData tb = {};
            tb.world = DirectX::XMMatrixTranspose(world);
            tb.view = DirectX::XMMatrixTranspose(view);
            tb.projection = DirectX::XMMatrixTranspose(proj);
            deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

            model->Draw(deviceContext, context.commonStates, world, view, proj, false,
                        [&]()
                        {
                            // バックフェイスカリングを行わない
                            deviceContext->RSSetState(context.commonStates.CullNone());

                            // ピクセルシェーダーにテクスチャとサンプラーをセット
                            deviceContext->PSSetShaderResources(0, 1, &texToUse);
                            auto sampler = context.commonStates.LinearWrap();
                            deviceContext->PSSetSamplers(0, 1, &sampler);

                            // カスタムの頂点・ピクセルシェーダーと入力レイアウトを適用
                            deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
                            deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);
                            deviceContext->IASetInputLayout(m_inputLayout.Get());

                            // 定数バッファをバインド
                            ID3D11Buffer* buffers[] = {m_transformBuffer.Get(), m_lightBuffer.Get(),
                                                       m_materialBuffer.Get()};
                            deviceContext->VSSetConstantBuffers(0, 3, buffers);
                            deviceContext->PSSetConstantBuffers(0, 3, buffers);
                        });
        };

        // 本体と左右のドアをカスタムシェーダーで描画
        drawWithCustomShader(m_elevatorModel, renderTransform);
        drawWithCustomShader(m_elevatorLeftDoor, leftDoor);
        drawWithCustomShader(m_elevatorRightDoor, rightDoor);
    }
    else
    {
        // カスタムシェーダー未ロード時は既存のBasicEffect描画へフォールバック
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

        auto drawSetup = [&]() { deviceContext->RSSetState(context.commonStates.CullNone()); };

        // 本体の描画
        if (m_elevatorModel)
        {
            m_elevatorModel->Draw(deviceContext, context.commonStates, renderTransform, view, proj, false, drawSetup);
        }

        // 左右のドアをそれぞれ逆方向にスライドさせて描画する
        if (m_elevatorLeftDoor)
        {
            m_elevatorLeftDoor->Draw(deviceContext, context.commonStates, leftDoor, view, proj, false, drawSetup);
        }

        if (m_elevatorRightDoor)
        {
            m_elevatorRightDoor->Draw(deviceContext, context.commonStates, rightDoor, view, proj, false, drawSetup);
        }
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