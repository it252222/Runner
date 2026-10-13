#include "pch.h"
#include "GameManager.h"
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <cstdlib>

#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include "../GameEngine/Engine/Component/BoxColliderComponent.h"
#include "../GameEngine/EngineRenderState.h"

#include "../GameEngine/Engine/System/PrefabManager.h"
#include "../GameEngine/Engine/Component/RigidBodyComponent.h"
#include "../GameEngine/Engine/Component/MeshRendererComponent.h"
#include "Component/DoorComponent.h"
#include "Component/LightComponent.h"

#include <GeometricPrimitive.h>

using namespace DirectX;

std::vector<std::shared_ptr<Item>> GameManager::s_carriedItems;
GameManager* GameManager::s_instance = nullptr;

GameManager::GameManager() : m_currentMapIndex(0), m_isPlayerEscaped(false)
{
    s_instance = this;
}

GameManager::~GameManager()
{
    if (s_instance == this)
    {
        s_instance = nullptr;
    }
}

void GameManager::Initialize(GameContext& gameContext)
{
    PrefabManager::GetInstance().RegisterComponent("RigidBody",
                                                   []() { return std::make_unique<RigidBodyComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Sphere Collider",
                                                   []() { return std::make_unique<SphereColliderComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Box Collider",
                                                   []() { return std::make_unique<BoxColliderComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Mesh Renderer",
                                                   []() { return std::make_unique<MeshRendererComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Door", []() { return std::make_unique<DoorComponent>(); });
    PrefabManager::GetInstance().RegisterComponent("Light", []() { return std::make_unique<LightComponent>(); });

    namespace fs = std::filesystem;
    fs::path prefabDir = fs::current_path() / "Runner" / "Resources" / "PrefabData";
    if (!fs::exists(prefabDir))
    {
        prefabDir = fs::current_path() / "Resources" / "PrefabData";
    }

    if (fs::exists(prefabDir))
    {
        for (const auto& entry : fs::directory_iterator(prefabDir))
        {
            if (entry.path().extension() == ".json")
            {
                std::string prefabName = entry.path().stem().string();
                PrefabManager::GetInstance().LoadPrefab(prefabName, entry.path().string());
            }
        }
    }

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

    if (auto playerPrefab = PrefabManager::GetInstance().Instantiate(gameContext, "Player", currentMap.playerStart))
    {
        // プレハブが Player クラスを継承している、あるいはdynamic_castでキャストできる場合
        m_player = std::unique_ptr<Player>(dynamic_cast<Player*>(playerPrefab.release()));
        if (m_player)
        {
            // 必要に応じて初期位置や向きを再設定
            m_player->Initialize(gameContext, currentMap.playerStart, currentMap.playerStartYaw);
        }
    }
    // 万が一プレハブが見つからない場合のフォールバック
    else
    {
        m_player = std::make_unique<Player>();
        m_player->Initialize(gameContext, currentMap.playerStart, currentMap.playerStartYaw);
    }

    m_enemies.clear();
    for (const auto& enemyData : currentMap.enemies)
    {
        auto enemy = std::make_unique<Enemy>();
        enemy->Initialize(gameContext, enemyData.startPos);
        m_enemies.push_back(std::move(enemy));
    }

    for (const auto& pInfo : currentMap.prefabs)
    {
        if (auto prefab = PrefabManager::GetInstance().Instantiate(gameContext, pInfo.name, pInfo.position))
        {
            m_stage->m_dynamicObjects.push_back(std::move(prefab));
        }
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

        if (mapObj.contains("prefabs"))
        {
            for (const auto& pObj : mapObj["prefabs"])
            {
                MapData::PrefabSpawnInfo pData;
                pData.name = pObj.value("name", "");
                pData.position = {pObj["pos"]["x"], pObj["pos"]["y"], pObj["pos"]["z"]};
                data.prefabs.push_back(pData);
            }
        }
        m_mapDataList.push_back(data);
    }
}

void GameManager::Update(GameContext& gameContext)
{
    // プレハブ処理をいつでも
    m_currentGameContext = &gameContext;

    float dt = static_cast<float>(gameContext.timer.GetElapsedSeconds());

    // 非Play時であっても、ダイナミックオブジェクトの更新を許可する
    if (m_stage)
    {
        for (auto& obj : m_stage->m_dynamicObjects)
        {
            obj->Update(dt, m_stage.get());
        }
    }

    if (!EngineRenderState::GetInstance().IsPlaying())
    {
        return;
    }

    if (m_isPaused)
    {
        return;
    }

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

        auto prefab = PrefabManager::GetInstance().Instantiate(gameContext, item->GetName(), dropPos);
        if (prefab)
        {
            m_stage->m_dynamicObjects.push_back(std::move(prefab));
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

void GameManager::Render(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    XMMATRIX proj;
    XMMATRIX mainView;
    DirectX::XMFLOAT3 cameraPos;
    DirectX::XMFLOAT3 lightPos = {};
    DirectX::XMFLOAT3 lightColor = {1.0f, 1.0f, 1.0f};
    float lightRange = 1.0f;

    if (gameContext.hasOverrideCamera)
    {
        mainView = gameContext.overrideView;
        proj = gameContext.overrideProj;
        cameraPos = gameContext.overridePos;

        lightPos = m_overridePos;
        lightColor = DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f);
        lightRange = 1000.0f;
    }
    else
    {
        auto size = gameContext.deviceResources.GetOutputSize();
        float aspectRatio = static_cast<float>(size.right) / static_cast<float>(size.bottom);

        proj = XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), aspectRatio, 0.1f, 100.0f);
        mainView = m_player->GetCamera()->GetViewMatrix();
        cameraPos = m_player->GetCamera()->GetPosition();

        if (m_player && m_player->GetTorch())
        {
            Torch* torch = m_player->GetTorch();
            lightPos = torch->GetPosition();
            lightRange = torch->GetRange();
            lightColor = torch->GetColor();
        }
    }

    // GameContext の共通ライトデータに情報を書き込む
    gameContext.currentLightData = {};
    gameContext.currentLightData.cameraPos = cameraPos;
    gameContext.currentLightData.parallaxScale = 0.0f;

// グローバルライトのデフォルト値
    gameContext.currentLightData.globalLightDir = DirectX::XMFLOAT3(0.5f, -1.0f, 0.5f);
    gameContext.currentLightData.globalLightIntensity = 0.5f;
    gameContext.currentLightData.globalLightColor = DirectX::XMFLOAT3(0.8f, 0.9f, 1.0f);
    gameContext.currentLightData.ambientIntensity = 0.2f;

    bool lightFound = false;
    for (const auto& obj : m_stage->m_dynamicObjects)
    {
        if (auto* lightComp = obj->GetComponent<LightComponent>())
        {
            if (lightComp->enabled)
            {
                // ローカルライトの設定
                gameContext.currentLightData.localLightPos = obj->GetPosition();
                gameContext.currentLightData.localLightRange = lightComp->range;
                gameContext.currentLightData.localLightColor = lightComp->color;
                gameContext.currentLightData.localLightIntensity = lightComp->intensity;
                gameContext.currentLightData.localLightDir = lightComp->direction;
                gameContext.currentLightData.localLightType = static_cast<int>(lightComp->type);
                gameContext.currentLightData.spotInnerAngle = lightComp->innerAngle;
                gameContext.currentLightData.spotOuterAngle = lightComp->outerAngle;
                lightFound = true;

                // グローバルライトの上書き設定が有効なら適用する
                if (lightComp->overrideGlobalLight)
                {
                    gameContext.currentLightData.globalLightDir = lightComp->globalDir;
                    gameContext.currentLightData.globalLightIntensity = lightComp->globalIntensity;
                    gameContext.currentLightData.globalLightColor = lightComp->globalColor;
                    gameContext.currentLightData.ambientIntensity = lightComp->ambientIntensity;
                }

                break;
            }
        }
    }
    // LightComponent が無ければ Torch（懐中電灯）を適用
    if (!lightFound && m_player && m_player->GetTorch())
    {
        Torch* torch = m_player->GetTorch();
        gameContext.currentLightData.localLightPos = torch->GetPosition();
        gameContext.currentLightData.localLightRange = torch->GetRange();
        gameContext.currentLightData.localLightColor = torch->GetColor();
        gameContext.currentLightData.localLightIntensity = 1.0f;
        gameContext.currentLightData.localLightType = 0; // Point Light
    }

    int floorIdx = m_stage->GetFloorIndex(cameraPos.y);

    context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);
    context->RSSetState(gameContext.commonStates.CullNone());

    m_stage->RenderWalls(gameContext, lightPos, lightColor, lightRange, cameraPos, mainView, proj);

    m_stage->RenderFloors(m_floor.get(), gameContext, lightPos, lightColor, lightRange, cameraPos, mainView, proj);
    m_stage->RenderCeilings(m_ceiling.get(), gameContext, lightPos, lightColor, lightRange, cameraPos, mainView, proj);

    m_stage->RenderObjects(gameContext, lightPos, lightColor, lightRange, cameraPos, mainView, proj, m_showHitboxes);

    // エディタカメラ（SceneView）がアクティブな場合は、フラグに関わらず常に当たり判定のワイヤーフレームを表示する
    if (m_showHitboxes || gameContext.hasOverrideCamera)
    {
        static std::unique_ptr<DirectX::GeometricPrimitive> spherePrimitive =
            DirectX::GeometricPrimitive::CreateSphere(context, 1.0f, 16);
        static std::unique_ptr<DirectX::GeometricPrimitive> boxPrimitive =
            DirectX::GeometricPrimitive::CreateBox(context, DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f));

        for (const auto& obj : m_stage->m_dynamicObjects)
        {
            DirectX::XMFLOAT3 objPos = obj->GetPosition();

            // Sphere Collider の可視化
            if (auto* sphereCol = obj->GetComponent<SphereColliderComponent>())
            {
                if (sphereCol->enabled)
                {
                    auto sphere = sphereCol->GetWorldSphere(objPos);
                    auto worldMat = DirectX::SimpleMath::Matrix::CreateScale(sphere.Radius) *
                                    DirectX::SimpleMath::Matrix::CreateTranslation(sphere.Center);
                    spherePrimitive->Draw(worldMat, mainView, proj, DirectX::Colors::LimeGreen, nullptr, true);
                }
            }

            // Box Collider の可視化
            for (auto& comp : obj->GetAllComponents())
            {
                if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
                {
                    if (boxCol->enabled)
                    {
                        auto obb = boxCol->GetWorldOBB(objPos, obj->GetRotation());
                        auto worldMat = DirectX::SimpleMath::Matrix::CreateScale(
                                            obb.Extents.x * 2.0f, obb.Extents.y * 2.0f, obb.Extents.z * 2.0f) *
                                        DirectX::SimpleMath::Matrix::CreateFromQuaternion(obb.Orientation) *
                                        DirectX::SimpleMath::Matrix::CreateTranslation(obb.Center);
                        boxPrimitive->Draw(worldMat, mainView, proj, DirectX::Colors::LimeGreen, nullptr, true);
                    }
                }
            }
        }
    }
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

bool GameManager::Raycast(const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& dir, float& outDist,
                          std::string& outName, DirectX::XMFLOAT3& outPos)
{
    DirectX::XMVECTOR origVec = DirectX::XMLoadFloat3(&origin);
    DirectX::XMVECTOR dirVec = DirectX::XMLoadFloat3(&dir);
    float closestDist = FLT_MAX;
    bool hasHit = false;

    for (const auto& obj : m_stage->m_dynamicObjects)
    {
        auto* collider = obj->GetComponent<SphereColliderComponent>();
        if (collider && collider->enabled)
        {
            float dist = 0.0f;
            DirectX::BoundingSphere sphere = collider->GetWorldSphere(obj->GetPosition());

            if (sphere.Intersects(origVec, dirVec, dist))
            {
                if (dist < closestDist)
                {
                    closestDist = dist;
                    outName = obj->GetName();
                    outPos = sphere.Center;
                    hasHit = true;
                }
            }
        }
    }
    for (const auto& enemy : m_enemies)
    {
        DirectX::BoundingSphere enemySphere(enemy->GetPosition(), 1.0f);
        float dist = 0.0f;
        if (enemySphere.Intersects(origVec, dirVec, dist))
        {
            if (dist < closestDist)
            {
                closestDist = dist;
                outName = "Enemy";
                outPos = enemy->GetPosition();
                hasHit = true;
            }
        }
    }

    if (hasHit)
    {
        outDist = closestDist;
        return true;
    }
    return false;
}

void GameManager::CreateEmptyObject()
{
    if (!m_stage)
        return;

    static int newObjectCount = 0;
    std::string newName = "New Object " + std::to_string(newObjectCount++);

    auto newObj = std::make_unique<GameObject>(newName);
    newObj->SetName(newName);

    DirectX::XMFLOAT3 spawnPos = {0.0f, 0.0f, 0.0f};
    if (m_player)
    {
        spawnPos = m_player->GetPosition();
        spawnPos.y += 1.0f;
        spawnPos.z += 2.0f;
    }
    newObj->SetPosition(spawnPos);

    m_stage->m_dynamicObjects.push_back(std::move(newObj));
}

void GameManager::SpawnPrefabInScene(const std::string& prefabName)
{
    if (!m_stage || !m_currentGameContext)
        return;

    DirectX::XMFLOAT3 spawnPos = {0.0f, 0.0f, 0.0f};
    if (m_player)
    {
        // プレイヤーの少し前にスポーンさせる
        spawnPos = m_player->GetPosition();
        DirectX::XMFLOAT3 fwd = m_player->GetCamera()->GetForward();
        spawnPos.x += fwd.x * 2.0f;
        spawnPos.z += fwd.z * 2.0f;
        spawnPos.y += 1.0f;
    }

    if (auto prefab = PrefabManager::GetInstance().Instantiate(*m_currentGameContext, prefabName, spawnPos))
    {
        m_stage->m_dynamicObjects.push_back(std::move(prefab));
    }
}

bool GameManager::GetIsPlayerDead() const
{
    return m_player ? m_player->GetIsDead() : false;
}

bool GameManager::GetIsPlayerEscaped() const
{
    return m_isPlayerEscaped;
}

void GameManager::PrepareResultData()
{
    if (m_player)
        s_carriedItems = m_player->GetInventory().GetItems();
}

std::vector<SelectedObjectInfo> GameManager::GetHierarchyObjects()
{
    std::vector<SelectedObjectInfo> result;

    if (m_player)
    {
        SelectedObjectInfo info;
        info.name = "Player";
        info.position = m_player->GetPosition();

        Player* playerPtr = m_player.get();
        info.setPosition = [playerPtr](const DirectX::XMFLOAT3& pos) { playerPtr->SetPosition(pos); };
        info.saveToFile = [this]() { SaveCurrentPlayerStart(); };
        info.componentOwner = playerPtr;

        result.push_back(info);
    }

    for (size_t i = 0; i < m_enemies.size(); ++i)
    {
        SelectedObjectInfo info;
        info.name = "Enemy " + std::to_string(i);
        info.position = m_enemies[i]->GetPosition();

        Enemy* enemyPtr = m_enemies[i].get();
        info.setPosition = [enemyPtr](const DirectX::XMFLOAT3& pos) { enemyPtr->SetPosition(pos); };
        info.saveToFile = [this, i]() { SaveEnemyStart(i); };
        info.componentOwner = enemyPtr;

        result.push_back(info);
    }

    if (m_stage)
    {
        for (size_t i = 0; i < m_stage->m_dynamicObjects.size(); ++i)
        {
            SelectedObjectInfo info;
            auto* objPtr = m_stage->m_dynamicObjects[i].get();

            std::string objName = objPtr->GetName();
            if (objName.empty())
                objName = "Unnamed Object";

            info.name = objName;
            info.position = objPtr->GetPosition();
            info.setPosition = [objPtr](const DirectX::XMFLOAT3& pos)
            { objPtr->SetPosition(DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z)); };
            info.componentOwner = objPtr;

            info.setName = [objPtr](const std::string& newName) { objPtr->SetName(newName); };
            info.saveToFile = [this]() { SaveMapConfig(); };

            info.deleteObject = [this, objPtr]()
            {
                if (m_stage)
                {
                    auto& objs = m_stage->m_dynamicObjects;
                    objs.erase(std::remove_if(objs.begin(), objs.end(), [objPtr](const std::unique_ptr<GameObject>& p)
                                              { return p.get() == objPtr; }),
                               objs.end());
                    SaveMapConfig();
                }
            };

            result.push_back(info);
        }
    }

    return result;
}

void GameManager::SaveCurrentPlayerStart()
{
    if (m_mapDataList.empty() || !m_player)
        return;

    m_mapDataList[m_currentMapIndex].playerStart = m_player->GetPosition();
    SaveMapConfig();
}

void GameManager::SaveEnemyStart(size_t index)
{
    if (m_mapDataList.empty() || index >= m_enemies.size())
        return;

    auto& mapData = m_mapDataList[m_currentMapIndex];
    if (index >= mapData.enemies.size())
        return;

    mapData.enemies[index].startPos = m_enemies[index]->GetPosition();
    SaveMapConfig();
}

void GameManager::SaveMapConfig()
{
    const std::string jsonPath = "Resources/Map/MapConfig.json";

    std::ifstream inFile(jsonPath);
    if (!inFile.is_open())
        return;

    nlohmann::json j;
    inFile >> j;
    inFile.close();

    if (m_currentMapIndex < 0 || static_cast<size_t>(m_currentMapIndex) >= j["maps"].size())
        return;

    auto& mapObj = j["maps"][m_currentMapIndex];
    const auto& mapData = m_mapDataList[m_currentMapIndex];

    mapObj["playerStart"]["x"] = mapData.playerStart.x;
    mapObj["playerStart"]["y"] = mapData.playerStart.y;
    mapObj["playerStart"]["z"] = mapData.playerStart.z;

    if (mapObj.contains("enemies"))
    {
        for (size_t i = 0; i < mapData.enemies.size() && i < mapObj["enemies"].size(); ++i)
        {
            mapObj["enemies"][i]["start"]["x"] = mapData.enemies[i].startPos.x;
            mapObj["enemies"][i]["start"]["y"] = mapData.enemies[i].startPos.y;
            mapObj["enemies"][i]["start"]["z"] = mapData.enemies[i].startPos.z;
        }
    }
    else if (mapObj.contains("enemyStart") && !mapData.enemies.empty())
    {
        mapObj["enemyStart"]["x"] = mapData.enemies[0].startPos.x;
        mapObj["enemyStart"]["y"] = mapData.enemies[0].startPos.y;
        mapObj["enemyStart"]["z"] = mapData.enemies[0].startPos.z;
    }

    nlohmann::json prefabsJson = nlohmann::json::array();
    if (m_stage)
    {
        for (const auto& obj : m_stage->m_dynamicObjects)
        {
            nlohmann::json pObj;
            pObj["name"] = obj->GetName();
            auto pos = obj->GetPosition();
            pObj["pos"] = {{"x", pos.x}, {"y", pos.y}, {"z", pos.z}};
            prefabsJson.push_back(pObj);
        }
    }
    mapObj["prefabs"] = prefabsJson;

    std::ofstream outFile(jsonPath);
    if (outFile.is_open())
    {
        outFile << j.dump(4);
    }
}