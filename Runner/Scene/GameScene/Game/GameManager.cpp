#include "pch.h"
#include "GameManager.h"
#include <fstream>
#include <nlohmann/json.hpp>

using namespace DirectX;

/**
 * @brief GameManagerクラスのコンストラクタ。
 */
GameManager::GameManager() : m_currentMapIndex(0), m_isPlayerEscaped(false)
{
}

/**
 * @brief マップ設定ファイル(JSON)を読み込み、多層ステージとキャラクター群を初期化します。
 * @param gameContext ゲーム全体の共有データ
 */
void GameManager::Initialize(GameContext& gameContext)
{
    LoadMapConfig("Resources/Map/MapConfig.json");

    if (m_mapDataList.empty())
        return;
    const MapData& currentMap = m_mapDataList[m_currentMapIndex];

    m_stage = std::make_unique<Stage>();
    m_stage->Initialize(gameContext, currentMap.csvPaths);

    m_floor = std::make_unique<Floor>();
    m_floor->Initialize(gameContext.deviceResources.GetD3DDevice(), gameContext.deviceResources.GetD3DDeviceContext(),
                        false);

    m_ceiling = std::make_unique<Floor>();
    m_ceiling->Initialize(gameContext.deviceResources.GetD3DDevice(), gameContext.deviceResources.GetD3DDeviceContext(),
                          true);

    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);

    m_player = std::make_unique<Player>();
    m_player->Initialize(gameContext, currentMap.playerStart, currentMap.playerStartYaw);

    // リストに登録されたすべての敵を生成し、それぞれのルートを割り当てる
    m_enemies.clear();
    for (const auto& enemyData : currentMap.enemies)
    {
        auto enemy = std::make_unique<Enemy>();
        enemy->Initialize(gameContext, enemyData.startPos);
        enemy->SetCheckpoints(enemyData.checkpoints);
        m_enemies.push_back(std::move(enemy));
    }

    m_uiManager = std::make_unique<UIManager>();
    m_uiManager->Initialize(gameContext, m_stage.get());

    m_isPlayerEscaped = false;
}

/**
 * @brief 指定されたJSONファイルから、複数の階層と複数の敵を持つマップデータを読み込みます。
 * @param jsonPath 読み込むJSONファイルのパス
 */
void GameManager::LoadMapConfig(const std::string& jsonPath)
{
    m_mapDataList.clear();
    std::ifstream file(jsonPath);
    if (!file.is_open())
        return;

    nlohmann::json j;
    file >> j;

    for (const auto& mapObj : j["maps"])
    {
        MapData data;
        data.name = mapObj["name"];

        for (const auto& path : mapObj["csvPaths"])
        {
            data.csvPaths.push_back(path);
        }

        data.playerStart = {mapObj["playerStart"]["x"], mapObj["playerStart"]["y"], mapObj["playerStart"]["z"]};
        data.playerStartYaw = mapObj.value("playerStartYaw", 0.0f);

        // 最新の複数敵フォーマットを読み込む
        if (mapObj.contains("enemies"))
        {
            for (const auto& eObj : mapObj["enemies"])
            {
                EnemyData eData;
                eData.startPos = {eObj["start"]["x"], eObj["start"]["y"], eObj["start"]["z"]};
                for (const auto& cp : eObj["checkpoints"])
                {
                    eData.checkpoints.push_back({cp["x"], cp["y"], cp["z"]});
                }
                data.enemies.push_back(eData);
            }
        }
        // 古いJSONデータとの後方互換性を保つためのフォールバック処理
        else if (mapObj.contains("enemyStart"))
        {
            EnemyData eData;
            eData.startPos = {mapObj["enemyStart"]["x"], mapObj["enemyStart"]["y"], mapObj["enemyStart"]["z"]};
            for (const auto& cp : mapObj["enemyCheckpoints"])
            {
                eData.checkpoints.push_back({cp["x"], cp["y"], cp["z"]});
            }
            data.enemies.push_back(eData);
        }

        m_mapDataList.push_back(data);
    }
}

/**
 * @brief ゲーム全体の進行、接触判定、階層移動ギミック、およびUIの更新を行います。
 * @param gameContext ゲーム全体の共有データ
 */
void GameManager::Update(GameContext& gameContext)
{
    m_player->Update(gameContext, m_stage.get());

    for (auto& enemy : m_enemies)
    {
        enemy->Update(gameContext, m_stage.get(), m_player.get());
    }

    if (m_player && !m_player->GetIsDead())
    {
        DirectX::XMFLOAT3 pPos = m_player->GetPosition();

        // すべての敵に対して接触判定を行い、一人でも触れたらゲームオーバー処理へ移行する
        for (auto& enemy : m_enemies)
        {
            DirectX::XMFLOAT3 ePos = enemy->GetPosition();
            float dx = pPos.x - ePos.x, dy = pPos.y - ePos.y, dz = pPos.z - ePos.z;

            if (dx * dx + dy * dy + dz * dz < 1.5f * 1.5f)
            {
                m_player->CatchByEnemy(enemy->GetFacePosition());
                break;
            }
        }
    }

    std::vector<DirectX::SimpleMath::Vector3> enemyPositions;
    for (auto& enemy : m_enemies)
    {
        enemyPositions.push_back(enemy->GetPosition());
    }
    m_uiManager->Update(gameContext, m_player.get(), enemyPositions);

    if (m_player && m_stage)
    {
        int gridX = 0, gridY = 0;
        int floorIdx = m_stage->GetFloorIndex(m_player->GetPosition().y);
        m_stage->WorldToGrid(m_player->GetPosition(), gridX, gridY);

        if (m_stage->GetTile(floorIdx, gridX, gridY) == Stage::TILE_EXIT)
        {
            m_isPlayerEscaped = true;
        }
    }
}

/**
 * @brief 3D空間全体と多層のマップを描画し、最後にUIレイヤーを描画します。
 * @param gameContext ゲーム全体の共有データ
 */
void GameManager::Render(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    auto size = gameContext.deviceResources.GetOutputSize();
    float aspectRatio = float(size.right) / float(size.bottom);
    XMMATRIX proj = XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), aspectRatio, 0.1f, 100.0f);

    DirectX::XMFLOAT3 cameraPos = m_player->GetCamera()->GetPosition();
    XMMATRIX mainView = m_player->GetCamera()->GetViewMatrix();
    Torch* torch = m_player->GetTorch();
    DirectX::XMFLOAT3 torchPos = torch->GetPosition();

    float floorHeight = -2.0f;
    ID3D11RenderTargetView* reflectionRTV = m_floor->GetReflectionRTV();
    ID3D11DepthStencilView* reflectionDSV = m_floor->GetReflectionDSV();
    if (reflectionRTV && reflectionDSV)
    {
        context->OMSetRenderTargets(1, &reflectionRTV, reflectionDSV);
        D3D11_VIEWPORT vp = {0, 0, (float)size.right, (float)size.bottom, 0.0f, 1.0f};
        context->RSSetViewports(1, &vp);

        const float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        context->ClearRenderTargetView(reflectionRTV, clearColor);
        context->ClearDepthStencilView(reflectionDSV, D3D11_CLEAR_DEPTH, 1.0f, 0);

        XMMATRIX reflectView = XMMatrixReflect(XMVectorSet(0.0f, 1.0f, 0.0f, -floorHeight)) * mainView;
        context->RSSetState(gameContext.commonStates.CullClockwise());
        context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);

        m_stage->RenderWalls(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, reflectView, proj);
        m_stage->RenderCeilings(m_ceiling.get(), gameContext, torchPos, cameraPos, reflectView, proj);
        torch->DrawDebug(reflectView, proj);
    }

    ID3D11RenderTargetView* mainRTV = gameContext.deviceResources.GetRenderTargetView();
    ID3D11DepthStencilView* mainDSV = gameContext.deviceResources.GetDepthStencilView();
    context->OMSetRenderTargets(1, &mainRTV, mainDSV);

    D3D11_VIEWPORT mainVp = {0, 0, (float)size.right, (float)size.bottom, 0.0f, 1.0f};
    context->RSSetViewports(1, &mainVp);
    context->RSSetState(gameContext.commonStates.CullNone());

    m_stage->RenderWalls(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, mainView, proj);
    torch->DrawDebug(mainView, proj);
    m_stage->RenderFloors(m_floor.get(), gameContext, torchPos, cameraPos, mainView, proj);
    m_stage->RenderCeilings(m_ceiling.get(), gameContext, torchPos, cameraPos, mainView, proj);
    m_stage->RenderObjects(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, mainView, proj);

    ID3D11ShaderResourceView* nullSRV = nullptr;
    context->PSSetShaderResources(4, 1, &nullSRV);

    for (auto& enemy : m_enemies)
    {
        enemy->Render(gameContext, mainView, proj);
    }

    m_player->Render(gameContext, mainView, proj);
    m_uiManager->Render(gameContext, mainView, proj);
}

/**
 * @brief プレイヤーが死亡したかどうかを取得します。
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