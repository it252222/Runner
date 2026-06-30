#include "pch.h"
#include "GameManager.h"

using namespace DirectX;

/**
 * @brief GameManagerクラスのコンストラクタ。カメラ位置やクリアフラグの初期化を行います。
 */
GameManager::GameManager() : m_cameraPos(0.0f, 0.0f, 0.0f), m_isPlayerEscaped(false)
{
}

/**
 * @brief ステージ、プレイヤー、敵、アイテム等のゲームに必要な全オブジェクトを生成・初期化します。
 * @param gameContext ゲーム全体の共有データ（デバイスやタイマー情報）
 */
void GameManager::Initialize(GameContext& gameContext)
{
    // マップ環境の構築
    m_stage = std::make_unique<Stage>();
    m_stage->Initialize(gameContext);

    // 床の初期化
    m_floor = std::make_unique<Floor>();
    m_floor->Initialize(gameContext.deviceResources.GetD3DDevice(), gameContext.deviceResources.GetD3DDeviceContext(),
                        false);

    // 天井の初期化（反射表現や水たまりを除外して生成する）
    m_ceiling = std::make_unique<Floor>();
    m_ceiling->Initialize(gameContext.deviceResources.GetD3DDevice(), gameContext.deviceResources.GetD3DDeviceContext(),
                          true);

    // プレイヤーと所持品の初期化
    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);

    m_player = std::make_unique<Player>();
    m_player->Initialize(gameContext, DirectX::XMFLOAT3(4.0f, 0.0f, -4.0f));
    m_cameraPos = DirectX::XMFLOAT3(0.0f, 0.0f, -6.0f);

    // 敵の初期化と巡回ルートの設定
    m_enemy = std::make_unique<Enemy>();
    m_enemy->Initialize(gameContext, DirectX::XMFLOAT3(40.0f, 0.0f, -24.0f));

    std::vector<DirectX::XMFLOAT3> route = {DirectX::XMFLOAT3(4.0f, 0.0f, -4.0f), DirectX::XMFLOAT3(4.0f, 0.0f, -36.0f),
                                            DirectX::XMFLOAT3(36.0f, 0.0f, -36.0f),
                                            DirectX::XMFLOAT3(36.0f, 0.0f, -4.0f)};
    m_enemy->SetCheckpoints(route);

    // UIの初期化
    m_miniMap = std::make_unique<MinimapUI>();
    m_miniMap->Initialize(gameContext.deviceResources.GetD3DDevice(), gameContext.deviceResources.GetD3DDeviceContext(),
                          m_stage.get());

    m_isPlayerEscaped = false;
}

/**
 * @brief ゲーム全体の進行を管理し、プレイヤーと敵の更新、接触判定、脱出判定を行います。
 * @param gameContext ゲーム全体の共有データ
 */
void GameManager::Update(GameContext& gameContext)
{
    m_player->Update(gameContext, m_stage.get());

    if (m_enemy)
    {
        m_enemy->Update(gameContext, m_stage.get(), m_player.get());
    }

    // プレイヤーが生存している場合のみ、敵との接触判定を行う
    if (m_enemy && m_player && !m_player->GetIsDead())
    {
        DirectX::XMFLOAT3 pPos = m_player->GetPosition();
        DirectX::XMFLOAT3 ePos = m_enemy->GetPosition();

        // 平方根による処理落ちを防ぐため、距離の2乗同士で比較を行う
        float dx = pPos.x - ePos.x;
        float dy = pPos.y - ePos.y;
        float dz = pPos.z - ePos.z;
        float distSq = dx * dx + dy * dy + dz * dz;

        // 捕獲距離内に到達した場合、プレイヤー側に敵の顔座標を渡して死亡演出へ移行させる
        float catchDist = 1.5f;
        if (distSq < catchDist * catchDist)
        {
            m_player->CatchByEnemy(m_enemy->GetFacePosition());
        }
    }

    // プレイヤーと敵の現在位置をミニマップUIに反映させる
    std::vector<DirectX::SimpleMath::Vector3> enemyPositions;
    if (m_enemy)
    {
        enemyPositions.push_back(m_enemy->GetPosition());
    }
    m_miniMap->Update(m_player->GetPosition(), enemyPositions);

    // プレイヤーがマップの特定マス（出口）に到達したかどうかの脱出判定
    if (m_player && m_stage)
    {
        DirectX::XMFLOAT3 playerPos = m_player->GetPosition();
        int gridX = 0;
        int gridY = 0;

        // プレイヤーのワールド座標をステージのグリッド座標に変換して照合する
        m_stage->WorldToGrid(playerPos, gridX, gridY);

        if (m_stage->IsExit(gridX, gridY))
        {
            m_isPlayerEscaped = true;
        }
    }
}

/**
 * @brief 床の鏡面反射などのレンダリングパスを構築し、ゲーム画面全体を描画します。
 * @param gameContext ゲーム全体の共有データ
 */
void GameManager::Render(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    auto size = gameContext.deviceResources.GetOutputSize();
    float aspectRatio = float(size.right) / float(size.bottom);

    // プロジェクション行列（視野角や描画距離）の設定
    XMMATRIX proj = XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), aspectRatio, 0.1f, 100.0f);

    // プレイヤーの視点情報と松明の光源情報を取得
    DirectX::XMFLOAT3 cameraPos = m_player->GetCameraPosition();
    DirectX::XMFLOAT3 cameraTarget = m_player->GetCameraTarget();
    Torch* torch = m_player->GetTorch();
    DirectX::XMFLOAT3 torchPos = torch->GetPosition();

    XMMATRIX mainView =
        XMMatrixLookAtLH(XMLoadFloat3(&cameraPos), XMLoadFloat3(&cameraTarget), XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));

    // 床の鏡面反射用キャンバスを取得する
    float floorHeight = -2.0f;
    ID3D11RenderTargetView* reflectionRTV = m_floor->GetReflectionRTV();
    ID3D11DepthStencilView* reflectionDSV = m_floor->GetReflectionDSV();

    // 鏡面反射パスの描画処理
    if (reflectionRTV && reflectionDSV)
    {
        context->OMSetRenderTargets(1, &reflectionRTV, reflectionDSV);

        D3D11_VIEWPORT vp = {};
        vp.Width = (float)size.right;
        vp.Height = (float)size.bottom;
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;
        vp.TopLeftX = 0;
        vp.TopLeftY = 0;
        context->RSSetViewports(1, &vp);

        const float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        context->ClearRenderTargetView(reflectionRTV, clearColor);
        context->ClearDepthStencilView(reflectionDSV, D3D11_CLEAR_DEPTH, 1.0f, 0);

        // 床の高さを基準に反転させたカメラ行列を作成し、鏡の世界を描画する
        XMVECTOR mirrorPlane = XMVectorSet(0.0f, 1.0f, 0.0f, -floorHeight);
        XMMATRIX reflectMatrix = XMMatrixReflect(mirrorPlane);
        XMMATRIX reflectView = reflectMatrix * mainView;

        // 反転しているため、カリング（背面非表示）の順序を時計回りに逆転させる
        context->RSSetState(gameContext.commonStates.CullClockwise());
        context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);

        m_stage->RenderWalls(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, reflectView, proj);
        m_stage->RenderCeilings(m_ceiling.get(), gameContext, torchPos, cameraPos, reflectView, proj);

        torch->DrawDebug(reflectView, proj);
    }

    // メインパス（通常の画面）の描画処理
    ID3D11RenderTargetView* mainRTV = gameContext.deviceResources.GetRenderTargetView();
    ID3D11DepthStencilView* mainDSV = gameContext.deviceResources.GetDepthStencilView();
    context->OMSetRenderTargets(1, &mainRTV, mainDSV);

    D3D11_VIEWPORT mainVp = {};
    mainVp.Width = (float)size.right;
    mainVp.Height = (float)size.bottom;
    mainVp.MinDepth = 0.0f;
    mainVp.MaxDepth = 1.0f;
    mainVp.TopLeftX = 0;
    mainVp.TopLeftY = 0;
    context->RSSetViewports(1, &mainVp);

    // 通常のカリング設定に戻して各オブジェクトを描画
    context->RSSetState(gameContext.commonStates.CullNone());

    m_stage->RenderWalls(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, mainView, proj);
    torch->DrawDebug(mainView, proj);

    m_stage->RenderFloors(m_floor.get(), gameContext, torchPos, cameraPos, mainView, proj);
    m_stage->RenderCeilings(m_ceiling.get(), gameContext, torchPos, cameraPos, mainView, proj);
    m_stage->RenderObjects(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, mainView, proj);

    // シェーダーリソースのバインドを解除して安全にリセットする
    ID3D11ShaderResourceView* nullSRV = nullptr;
    context->PSSetShaderResources(4, 1, &nullSRV);

    m_enemy->Render(gameContext, mainView, proj);
    m_player->Render(gameContext, mainView, proj);
    m_miniMap->Render(gameContext);
}

/**
 * @brief プレイヤーが死亡（ジャンプスケア演出終了後）したかどうかを取得します。
 * @return プレイヤーが死亡している場合は true を返します。
 */
bool GameManager::GetIsPlayerDead() const
{
    return m_player ? m_player->GetIsDead() : false;
}

/**
 * @brief プレイヤーが出口に到達し、ゲームをクリアしたかを取得します。
 * @return プレイヤーが脱出済みの場合は true を返します。
 */
bool GameManager::GetIsPlayerEscaped() const
{
    return m_isPlayerEscaped;
}