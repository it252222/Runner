#include "pch.h"
#include "GameManager.h"
#include <fstream>
#include <nlohmann/json.hpp>
#include <cstdlib>

using namespace DirectX;

std::vector<std::shared_ptr<Item>> GameManager::s_carriedItems;

/**
 * @brief コンストラクタ。
 */
GameManager::GameManager() : m_currentMapIndex(0), m_isPlayerEscaped(false)
{
}

/**
 * @brief JSONを読み込みステージとキャラクター、UIを初期化します。
 * @param gameContext ゲーム全体の共有データ
 */
void GameManager::Initialize(GameContext& gameContext)
{
    // ★追加: 新しいゲームを始める際に、前回のプレイで持ち越したアイテム情報をリセットする
    s_carriedItems.clear();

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

    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(gameContext.deviceResources.GetD3DDeviceContext());
    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(gameContext.deviceResources.GetD3DDevice(), L"Resources/font/Lubrifont_18.spritefont");

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = 1;
    desc.Height = 1;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    uint32_t color = 0xFFFFFFFF;
    D3D11_SUBRESOURCE_DATA initData = {&color, sizeof(uint32_t), 0};
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    gameContext.deviceResources.GetD3DDevice()->CreateTexture2D(&desc, &initData, texture.GetAddressOf());
    gameContext.deviceResources.GetD3DDevice()->CreateShaderResourceView(texture.Get(), nullptr,
                                                                         m_whiteTexture.GetAddressOf());

    m_settingsUI = std::make_unique<SettingsUI>();
    m_settingsUI->Initialize(gameContext);
    m_isSettingsOpen = false;
    m_prevEsc = false;
    m_returnToTitle = false;

    m_isPlayerEscaped = false;
    m_prevF = false;
}

/**
 * @brief 指定されたJSONファイルからマップデータを読み込みます。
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
            data.csvPaths.push_back(path);

        data.playerStart = {mapObj["playerStart"]["x"], mapObj["playerStart"]["y"], mapObj["playerStart"]["z"]};
        data.playerStartYaw = mapObj.value("playerStartYaw", 0.0f);

        if (mapObj.contains("enemies"))
        {
            for (const auto& eObj : mapObj["enemies"])
            {
                EnemyData eData;
                eData.startPos = {eObj["start"]["x"], eObj["start"]["y"], eObj["start"]["z"]};
                for (const auto& cp : eObj["checkpoints"])
                    eData.checkpoints.push_back({cp["x"], cp["y"], cp["z"]});
                data.enemies.push_back(eData);
            }
        }
        else if (mapObj.contains("enemyStart"))
        {
            EnemyData eData;
            eData.startPos = {mapObj["enemyStart"]["x"], mapObj["enemyStart"]["y"], mapObj["enemyStart"]["z"]};
            for (const auto& cp : mapObj["enemyCheckpoints"])
                eData.checkpoints.push_back({cp["x"], cp["y"], cp["z"]});
            data.enemies.push_back(eData);
        }
        m_mapDataList.push_back(data);
    }
}

/**
 * @brief ゲーム全体の進行、接触判定、UIの更新を行います。
 * @param gameContext ゲーム全体の共有データ
 */
void GameManager::Update(GameContext& gameContext)
{
    float dt = static_cast<float>(gameContext.timer.GetElapsedSeconds());
    auto state = DirectX::Keyboard::Get().GetState();

    if (state.Escape && !m_prevEsc)
    {
        m_isSettingsOpen = !m_isSettingsOpen;
        if (m_isSettingsOpen)
        {
            m_settingsUI->ResetState();
        }
    }
    m_prevEsc = state.Escape;

    if (m_isSettingsOpen)
    {
        while (ShowCursor(TRUE) < 0)
            ;
        auto res = m_settingsUI->Update(gameContext, true);
        if (res == SettingsUI::Result::Close)
            m_isSettingsOpen = false;
        if (res == SettingsUI::Result::ReturnToTitle)
            m_returnToTitle = true;
        return;
    }

    if (state.F3 && !m_prevF3)
        m_showHitboxes = !m_showHitboxes;
    m_prevF3 = state.F3;

    m_player->Update(gameContext, m_stage.get());

    auto droppedItems = m_player->GetInventory().GetAndClearDroppedItems();
    for (const auto& item : droppedItems)
    {
        DirectX::XMFLOAT3 dropPos = m_player->GetPosition();
        dropPos.y += ITEM_DROP_Y_OFFSET;
        dropPos.x += ((rand() % 100) / 100.0f - 0.5f) * ITEM_DROP_SCATTER;
        dropPos.z += ((rand() % 100) / 100.0f - 0.5f) * ITEM_DROP_SCATTER;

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
    m_canInteractElevator = false;

    if (m_player && m_stage && m_stage->GetElevator())
    {
        m_stage->GetElevator()->Update(dt);

        DirectX::XMFLOAT3 cameraPos = m_player->GetCamera()->GetPosition();
        DirectX::XMMATRIX view = m_player->GetCamera()->GetViewMatrix();
        DirectX::XMFLOAT4X4 v;
        DirectX::XMStoreFloat4x4(&v, view);
        DirectX::SimpleMath::Vector3 camForward(v._13, v._23, v._33);

        m_canInteractElevator = m_stage->GetElevator()->IsLookingAtButton(cameraPos, camForward);

        if (state.F && !m_prevF && m_canInteractElevator)
        {
            m_stage->GetElevator()->TryInteract(cameraPos, camForward);
        }

        if (m_stage->GetElevator()->GetFadeAlpha() >= 1.0f)
        {
            m_isPlayerEscaped = true;
        }
    }

    m_prevF = state.F;
}

/**
 * @brief 3D空間全体とUIレイヤーを描画します。
 * @param gameContext ゲーム全体の共有データ
 */
void GameManager::Render(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    auto size = gameContext.deviceResources.GetOutputSize();
    float aspectRatio = static_cast<float>(size.right) / static_cast<float>(size.bottom);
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

    if (m_isSettingsOpen)
    {
        m_settingsUI->Draw(gameContext, m_textRenderer.get(), true);
    }

    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, gameContext.commonStates.NonPremultiplied());

    if (m_canInteractElevator && !m_isSettingsOpen)
    {
        auto outSize = gameContext.deviceResources.GetOutputSize();
        DirectX::SimpleMath::Viewport vp(0.0f, 0.0f, static_cast<float>(outSize.right - outSize.left),
                                         static_cast<float>(outSize.bottom - outSize.top));

        DirectX::SimpleMath::Vector3 buttonPos = m_stage->GetElevator()->GetButtonWorldPosition();
        DirectX::SimpleMath::Vector3 screenPos =
            vp.Project(buttonPos, proj, mainView, DirectX::SimpleMath::Matrix::Identity);

        float tx = screenPos.x;
        float ty = screenPos.y - POPUP_TEXT_OFFSET_Y;

        RECT textRect = {(LONG)(tx - POPUP_TEXT_HALF_WIDTH), (LONG)(ty - POPUP_TEXT_HALF_HEIGHT),
                         (LONG)(tx + POPUP_TEXT_HALF_WIDTH), (LONG)(ty + POPUP_TEXT_HALF_HEIGHT)};
        m_textRenderer->DrawStringInRect(m_spriteBatch.get(), L"[F] Exit", textRect,
                                         DirectX::SimpleMath::Color(1.f, 1.f, 1.f, 1.f), TextAlignment::Center,
                                         POPUP_TEXT_SCALE);
    }

    float fadeAlpha = m_stage->GetElevator() ? m_stage->GetElevator()->GetFadeAlpha() : 0.0f;
    if (fadeAlpha > 0.0f)
    {
        auto outSize = gameContext.deviceResources.GetOutputSize();
        RECT rect = {0, 0, outSize.right - outSize.left, outSize.bottom - outSize.top};
        m_spriteBatch->Draw(m_whiteTexture.Get(), rect, DirectX::SimpleMath::Color(0.f, 0.f, 0.f, fadeAlpha));
    }

    m_spriteBatch->End();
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

/**
 * @brief プレイヤーが脱出した際、インベントリの中身をリザルト用に保存します。
 */
void GameManager::PrepareResultData()
{
    if (m_player)
        s_carriedItems = m_player->GetInventory().GetItems();
}