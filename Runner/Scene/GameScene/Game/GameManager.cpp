#include "pch.h"
#include "GameManager.h"
#include <fstream>
#include <nlohmann/json.hpp>
#include <cstdlib> // ランダム用に追加

using namespace DirectX;

std::vector<std::shared_ptr<Item>> GameManager::s_carriedItems;

GameManager::GameManager() : m_currentMapIndex(0), m_isPlayerEscaped(false)
{
}

/**
 * @brief JSONを読み込みステージとキャラクターを初期化します。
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

    m_reflectionMap = std::make_unique<ReflectionMap>();
    m_reflectionMap->Initialize(gameContext.deviceResources.GetD3DDevice(),
                                gameContext.deviceResources.GetOutputSize().right,
                                gameContext.deviceResources.GetOutputSize().bottom);

    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);

    m_player = std::make_unique<Player>();
    m_player->Initialize(gameContext, currentMap.playerStart, currentMap.playerStartYaw);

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
 * @brief 指定されたJSONファイルからマップデータを読み込みます。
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
 */
void GameManager::Update(GameContext& gameContext)
{
    auto state = DirectX::Keyboard::Get().GetState();
    if (state.F3 && !m_prevF3)
        m_showHitboxes = !m_showHitboxes;
    m_prevF3 = state.F3;

    m_player->Update(gameContext, m_stage.get());

    // ==========================================
    // ★追加: 捨てられたアイテムを3D空間（足元）に再配置する
    // ==========================================
    auto droppedItems = m_player->GetInventory().GetAndClearDroppedItems();
    for (const auto& item : droppedItems)
    {
        // プレイヤーの現在位置をベースにする
        DirectX::XMFLOAT3 dropPos = m_player->GetPosition();

        // 足元付近に出現させるため、少し上に浮かせて、ランダムに散らす（複数捨てた時の重なり防止）
        dropPos.y += 0.5f;
        dropPos.x += ((rand() % 100) / 100.0f - 0.5f) * 1.0f;
        dropPos.z += ((rand() % 100) / 100.0f - 0.5f) * 1.0f;

        // アイテムの名前に応じてステージのリストに3Dオブジェクトとして追加
        if (item->GetName() == "Golden Bar")
        {
            auto bar = std::make_unique<GoldenBarObject>();
            bar->Initialize(gameContext, dropPos);
            m_stage->m_goldenBars.push_back(std::move(bar));
        }
        else if (item->GetName() == "Utah_Teapot")
        {
            auto teapot = std::make_unique<UtahTeapotObject>();
            teapot->Initialize(gameContext, dropPos);
            m_stage->m_utahTeapots.push_back(std::move(teapot));
        }
    }

    int playerFloor = m_stage->GetFloorIndex(m_player->GetPosition().y);

    for (auto& enemy : m_enemies)
    {
        DirectX::XMFLOAT3 ePos = enemy->GetPosition();
        if (std::abs(m_stage->GetFloorIndex(ePos.y) - playerFloor) > 1)
            continue;
        enemy->Update(gameContext, m_stage.get(), m_player.get());
    }

    if (m_player && !m_player->GetIsDead())
    {
        DirectX::XMFLOAT3 pPos = m_player->GetPosition();
        for (auto& enemy : m_enemies)
        {
            DirectX::XMFLOAT3 ePos = enemy->GetPosition();
            float dx = pPos.x - ePos.x, dy = pPos.y - ePos.y, dz = pPos.z - ePos.z;

            if (dx * dx + dy * dy + dz * dz < 2.0f * 2.0f)
            {
                m_player->CatchByEnemy(enemy->GetFacePosition());
                break;
            }
        }
    }

    std::vector<DirectX::SimpleMath::Vector3> enemyPositions;
    for (auto& enemy : m_enemies)
        enemyPositions.push_back(enemy->GetPosition());

    m_uiManager->Update(gameContext, m_player.get(), enemyPositions);

    if (m_player && m_stage)
    {
        int gridX = 0, gridY = 0;
        int floorIdx = m_stage->GetFloorIndex(m_player->GetPosition().y);
        m_stage->WorldToGrid(m_player->GetPosition(), gridX, gridY);

        if (m_stage->GetTile(floorIdx, gridX, gridY) == Stage::TILE_EXIT)
            m_isPlayerEscaped = true;
    }
}

/**
 * @brief 3D空間全体と多層のマップを描画し、最後にUIレイヤーを描画します。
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

    int floorIdx = m_stage->GetFloorIndex(cameraPos.y);

    context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);
    context->RSSetState(gameContext.commonStates.CullNone());

    m_stage->RenderWalls(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, mainView, proj);
    torch->DrawDebug(mainView, proj);

    m_stage->RenderFloors(m_floor.get(), gameContext, torchPos, cameraPos, mainView, proj);
    m_stage->RenderCeilings(m_ceiling.get(), gameContext, torchPos, cameraPos, mainView, proj);

    m_stage->RenderObjects(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, mainView, proj,
                           m_showHitboxes);

    ID3D11ShaderResourceView* nullSRV = nullptr;
    context->PSSetShaderResources(4, 1, &nullSRV);

    for (auto& enemy : m_enemies)
    {
        DirectX::XMFLOAT3 ePos = enemy->GetPosition();
        if (std::abs(m_stage->GetFloorIndex(ePos.y) - floorIdx) > 1)
            continue;

        float dx = ePos.x - cameraPos.x, dz = ePos.z - cameraPos.z;
        if (dx * dx + dz * dz > 40.0f * 40.0f)
            continue;

        DirectX::XMVECTOR ePosVec = DirectX::XMVectorSet(ePos.x, ePos.y, ePos.z, 1.0f);
        if (DirectX::XMVectorGetZ(DirectX::XMVector4Transform(ePosVec, mainView)) < -2.0f)
            continue;

        enemy->Render(gameContext, mainView, proj, m_showHitboxes);
    }

    m_player->Render(gameContext, mainView, proj, m_showHitboxes);
    m_uiManager->Render(gameContext, mainView, proj);
}

/**
 * @brief プレイヤーが死亡したかどうかを取得します。
 */
bool GameManager::GetIsPlayerDead() const
{
    return m_player ? m_player->GetIsDead() : false;
}

/**
 * @brief プレイヤーが出口に到達し、ゲームをクリアしたかを取得します。
 */
bool GameManager::GetIsPlayerEscaped() const
{
    return m_isPlayerEscaped;
}

/**
 * @brief プレイヤーが脱出した際、インベントリの中身をリザルト用の静的変数に保存します。
 */
void GameManager::PrepareResultData()
{
    if (m_player)
    {
        s_carriedItems = m_player->GetInventory().GetItems();
    }
}