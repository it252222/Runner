#include "pch.h"
#include "StageEditor.h"
#include <fstream>
#include <sstream>
#include <Mouse.h>
#include <Keyboard.h>
#include <filesystem>
#include <nlohmann/json.hpp>

/**
 * @brief StageEditorクラスのコンストラクタ。内部のカメラ座標を初期化します。
 */
StageEditor::StageEditor()
    : m_cameraPos(0.0f, 0.0f), m_font(nullptr), m_blankTexture(nullptr), m_debugMessage(L""), m_debugTimer(0.0f)
{
}

/**
 * @brief エディタの描画に必要なスプライトバッチ、フォント、テクスチャを初期化します。
 * @param device リソース生成用のDirect3Dデバイス
 * @param context デバイスコンテキスト
 */
void StageEditor::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context);
    m_states = std::make_unique<DirectX::CommonStates>(device);

    CreateBlankTexture(device);

    const wchar_t* fontPaths[] = {L"Resources/font/SegoeUI_18.spritefont",
                                  L"Resources/SegoeUI_18.spritefont",
                                  L"SegoeUI_18.spritefont",
                                  L"Resources/font/meiryo.spritefont",
                                  L"Resources/font/consolas.spritefont",
                                  L"Resources/font/arial.spritefont",
                                  L"Resources/meiryo.spritefont",
                                  L"meiryo.spritefont"};

    for (const auto& path : fontPaths)
    {
        if (std::filesystem::exists(path))
        {
            m_font = std::make_unique<DirectX::SpriteFont>(device, path);
            break;
        }
    }

    if (!m_font)
    {
        OutputDebugStringA(
            "\n[警告] .spritefontファイルが見つからないため、文字は表示されませんがツールは使用可能です。\n\n");
    }

    m_prevScrollWheelValue = DirectX::Mouse::Get().GetState().scrollWheelValue;
    m_zoom = 24.0f;
    m_cameraPos = DirectX::SimpleMath::Vector2(DEFAULT_MAP_WIDTH * m_zoom / 2.0f, DEFAULT_MAP_HEIGHT * m_zoom / 2.0f);

    m_mapWidth = DEFAULT_MAP_WIDTH;
    m_mapHeight = DEFAULT_MAP_HEIGHT;

    m_grid3D.clear();
    std::vector<std::vector<int>> emptyGrid(m_mapHeight, std::vector<int>(m_mapWidth, TILE_NONE));
    m_grid3D.push_back(emptyGrid);

    m_currentFloorIdx = 0;

    m_editorEnemies.clear();
    m_editorEnemies.push_back(EditorEnemyData());
    m_currentEnemyIdx = 0;
}

/**
 * @brief 単色を描画するための白無地テクスチャを生成します。
 * @param device リソース生成用のDirect3Dデバイス
 */
void StageEditor::CreateBlankTexture(ID3D11Device* device)
{
    uint32_t pixel = 0xFFFFFFFF;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = 1;
    desc.Height = 1;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = &pixel;
    initData.SysMemPitch = sizeof(uint32_t);

    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
    device->CreateTexture2D(&desc, &initData, tex.GetAddressOf());
    device->CreateShaderResourceView(tex.Get(), nullptr, m_blankTexture.ReleaseAndGetAddressOf());
}

/**
 * @brief JSONファイルからマップの構成データと各階層のCSVを読み込みます。
 * @param jsonPath 読み込むJSONファイルのパス
 * @param mapIndex 編集対象とするマップの配列インデックス
 */
void StageEditor::LoadMapData(const std::string& jsonPath, int mapIndex)
{
    std::ifstream file(jsonPath);
    if (!file.is_open())
        return;

    nlohmann::json j;
    file >> j;

    const auto& mapObj = j["maps"][mapIndex];
    m_mapName = mapObj["name"];

    m_csvPaths.clear();
    for (const auto& path : mapObj["csvPaths"])
        m_csvPaths.push_back(path);

    m_playerStart = {mapObj["playerStart"]["x"], mapObj["playerStart"]["y"], mapObj["playerStart"]["z"]};
    m_playerStartYaw = mapObj.value("playerStartYaw", 0.0f);

    m_editorEnemies.clear();
    if (mapObj.contains("enemies"))
    {
        for (const auto& eObj : mapObj["enemies"])
        {
            EditorEnemyData eData;
            eData.startPos = {eObj["start"]["x"], eObj["start"]["y"], eObj["start"]["z"]};
            eData.hasStart = true;
            for (const auto& cp : eObj["checkpoints"])
            {
                eData.checkpoints.push_back(DirectX::SimpleMath::Vector3(cp["x"], cp["y"], cp["z"]));
            }
            m_editorEnemies.push_back(eData);
        }
    }
    else if (mapObj.contains("enemyStart"))
    {
        EditorEnemyData eData;
        eData.startPos = {mapObj["enemyStart"]["x"], mapObj["enemyStart"]["y"], mapObj["enemyStart"]["z"]};
        eData.hasStart = true;
        for (const auto& cp : mapObj["enemyCheckpoints"])
        {
            eData.checkpoints.push_back(DirectX::SimpleMath::Vector3(cp["x"], cp["y"], cp["z"]));
        }
        m_editorEnemies.push_back(eData);
    }

    if (m_editorEnemies.empty())
        m_editorEnemies.push_back(EditorEnemyData());
    m_currentEnemyIdx = 0;

    m_grid3D.clear();
    m_grid3D.resize(m_csvPaths.size());

    int floorIdx = 0;
    for (const auto& path : m_csvPaths)
    {
        LoadCSV(floorIdx, path);
        floorIdx++;
    }

    ResizeMap();
    m_currentFloorIdx = 0;
}

/**
 * @brief 編集したマップデータをCSVファイルに書き出し、JSONファイルも更新して保存します。
 * @param jsonPath 保存先のJSONファイルのパス
 * @param mapIndex 上書き対象とするマップの配列インデックス
 */
void StageEditor::SaveMapData(const std::string& jsonPath, int mapIndex)
{
    int floorIdx = 0;
    for (const auto& path : m_csvPaths)
    {
        SaveCSV(floorIdx, path);
        floorIdx++;
    }

    std::ifstream inFile(jsonPath);
    nlohmann::json j;
    if (inFile.is_open())
    {
        inFile >> j;
        inFile.close();
    }

    auto& mapObj = j["maps"][mapIndex];
    mapObj["csvPaths"].clear();
    for (const auto& path : m_csvPaths)
        mapObj["csvPaths"].push_back(path);

    mapObj.erase("enemyStart");
    mapObj.erase("enemyCheckpoints");

    mapObj["enemies"] = nlohmann::json::array();
    for (const auto& e : m_editorEnemies)
    {
        if (!e.hasStart)
            continue;

        nlohmann::json eJson;
        eJson["start"] = {{"x", e.startPos.x}, {"y", e.startPos.y}, {"z", e.startPos.z}};
        eJson["checkpoints"] = nlohmann::json::array();
        for (const auto& cp : e.checkpoints)
        {
            eJson["checkpoints"].push_back({{"x", cp.x}, {"y", cp.y}, {"z", cp.z}});
        }
        mapObj["enemies"].push_back(eJson);
    }

    std::ofstream outFile(jsonPath);
    if (outFile.is_open())
        outFile << j.dump(4);

    // ★セーブ完了のメッセージをセット
    m_debugMessage = L"Save Completed !";
    m_debugTimer = 3.0f; // 3秒間表示する
}

/**
 * @brief 指定されたパスのCSVファイルを読み込み、指定の階層のグリッドデータとして展開します。
 * @param floorIdx 読み込み先となる階層のインデックス
 * @param path 読み込むCSVファイルのパス
 */
void StageEditor::LoadCSV(int floorIdx, const std::string& path)
{
    std::vector<std::vector<int>> grid2D;
    std::ifstream file(path);
    if (file.is_open())
    {
        std::string line;
        while (std::getline(file, line))
        {
            std::vector<int> row;
            std::stringstream ss(line);
            std::string cell;
            while (std::getline(ss, cell, ','))
            {
                if (!cell.empty() && cell != "\r")
                    row.push_back(std::stoi(cell));
            }
            if (!row.empty())
                grid2D.push_back(row);
        }
    }

    if (grid2D.empty())
        grid2D.assign(DEFAULT_MAP_HEIGHT, std::vector<int>(DEFAULT_MAP_WIDTH, TILE_NONE));

    m_grid3D[floorIdx] = grid2D;

    if (grid2D.size() > static_cast<size_t>(m_mapHeight))
        m_mapHeight = static_cast<int>(grid2D.size());
    if (grid2D[0].size() > static_cast<size_t>(m_mapWidth))
        m_mapWidth = static_cast<int>(grid2D[0].size());
}

/**
 * @brief 指定の階層のグリッドデータをカンマ区切りの文字列に変換し、CSVファイルとして保存します。
 * @param floorIdx 保存対象となる階層のインデックス
 * @param path 保存先のCSVファイルパス
 */
void StageEditor::SaveCSV(int floorIdx, const std::string& path)
{
    std::ofstream file(path);
    if (!file.is_open())
        return;

    const auto& grid2D = m_grid3D[floorIdx];
    for (size_t y = 0; y < grid2D.size(); ++y)
    {
        for (size_t x = 0; x < grid2D[y].size(); ++x)
        {
            file << grid2D[y][x];
            if (x < grid2D[y].size() - 1)
                file << ",";
        }
        file << "\n";
    }
}

/**
 * @brief マップに新しい階層を追加し、データを拡張します。
 */
void StageEditor::AddNewFloor()
{
    int newFloorIdx = static_cast<int>(m_csvPaths.size());
    std::string newPath = "Resources/Map/Floor_" + std::to_string(newFloorIdx + 1) + ".csv";

    m_csvPaths.push_back(newPath);

    std::vector<std::vector<int>> newGrid(m_mapHeight, std::vector<int>(m_mapWidth, TILE_NONE));
    m_grid3D.push_back(newGrid);

    m_currentFloorIdx = newFloorIdx;
}

/**
 * @brief マップ全体の配列サイズを変更し、すべての階層の幅と高さを同期させます。
 */
void StageEditor::ResizeMap()
{
    for (auto& grid : m_grid3D)
    {
        grid.resize(m_mapHeight);
        for (auto& row : grid)
        {
            row.resize(m_mapWidth, TILE_NONE);
        }
    }
}

/**
 * @brief マウス操作やサイドバーのUI入力、カメラ移動、敵の配置と削除などを更新します。
 * @param context ゲーム全体の共有データ
 */
void StageEditor::Update(GameContext& context)
{
    if (m_grid3D.empty())
        return;

    // ★デバッグメッセージ用のタイマー更新
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());
    if (m_debugTimer > 0.0f)
    {
        m_debugTimer -= dt;
    }

    auto mouseState = DirectX::Mouse::Get().GetState();
    auto kbState = DirectX::Keyboard::Get().GetState();

    bool clicked = mouseState.leftButton && !m_prevLeftButton;
    bool rClicked = mouseState.rightButton && !m_prevRightButton;

    if (kbState.S && !m_prevS)
    {
        SaveMapData("Resources/Map/MapConfig.json", 0);
    }
    if (kbState.N && !m_prevN)
    {
        AddNewFloor();
    }
    if (kbState.Q && !m_prevQ)
    {
        if (m_currentFloorIdx > 0)
            m_currentFloorIdx--; // 下の階層へ
    }
    if (kbState.E && !m_prevE)
    {
        if (m_currentFloorIdx < static_cast<int>(m_grid3D.size()) - 1)
            m_currentFloorIdx++; // 上の階層へ
    }

    m_prevS = kbState.S;
    m_prevN = kbState.N;
    m_prevQ = kbState.Q;
    m_prevE = kbState.E;

    m_prevLeftButton = mouseState.leftButton;
    m_prevRightButton = mouseState.rightButton;

    auto outputSize = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(outputSize.right - outputSize.left);
    float screenH = static_cast<float>(outputSize.bottom - outputSize.top);
    DirectX::SimpleMath::Vector2 screenCenter(screenW / 2.0f, screenH / 2.0f);

    float sidebarWidth = 260.0f;
    float sidebarX = screenW - sidebarWidth;

    if (mouseState.x > sidebarX)
    {
        if (clicked)
        {
            float my = static_cast<float>(mouseState.y);

            if (my >= 20 && my <= 45)
                SaveMapData("Resources/Map/MapConfig.json", 0);
            if (my >= 55 && my <= 80)
                AddNewFloor();

            float fy = 110;
            for (int i = 0; i < static_cast<int>(m_grid3D.size()); ++i)
            {
                if (my >= fy && my <= fy + 25)
                    m_currentFloorIdx = i;
                fy += 30;
            }

            float ty = fy + 25;
            int tools[] = {TILE_WALL,     TILE_NONE,     TILE_EXIT,        TILE_STAIRS_N,   TILE_STAIRS_E,
                           TILE_STAIRS_S, TILE_STAIRS_W, TOOL_ENEMY_START, TOOL_ENEMY_ROUTE};
            for (int i = 0; i < 9; ++i)
            {
                if (my >= ty && my <= ty + 25)
                    m_selectedTileId = tools[i];
                ty += 30;
            }

            float sy = ty + 25;
            if (my >= sy && my <= sy + 25)
            {
                if (mouseState.x < sidebarX + 130)
                    m_mapWidth++;
                else if (m_mapWidth > 1)
                    m_mapWidth--;
                ResizeMap();
            }
            if (my >= sy + 30 && my <= sy + 55)
            {
                if (mouseState.x < sidebarX + 130)
                    m_mapHeight++;
                else if (m_mapHeight > 1)
                    m_mapHeight--;
                ResizeMap();
            }

            float ey = sy + 80;
            if (my >= ey && my <= ey + 25)
            {
                if (mouseState.x < sidebarX + 80 && m_currentEnemyIdx > 0)
                    m_currentEnemyIdx--;
                else if (mouseState.x > sidebarX + 180 &&
                         m_currentEnemyIdx < static_cast<int>(m_editorEnemies.size()) - 1)
                    m_currentEnemyIdx++;
            }
            if (my >= ey + 30 && my <= ey + 55)
            {
                m_editorEnemies.push_back(EditorEnemyData());
                m_currentEnemyIdx = static_cast<int>(m_editorEnemies.size()) - 1;
            }
            if (my >= ey + 60 && my <= ey + 85)
            {
                if (!m_editorEnemies.empty())
                {
                    m_editorEnemies.erase(m_editorEnemies.begin() + m_currentEnemyIdx);
                    if (m_editorEnemies.empty())
                        m_editorEnemies.push_back(EditorEnemyData());
                    if (m_currentEnemyIdx >= static_cast<int>(m_editorEnemies.size()))
                        m_currentEnemyIdx = static_cast<int>(m_editorEnemies.size()) - 1;
                }
            }
        }
    }
    else
    {
        if (mouseState.scrollWheelValue != m_prevScrollWheelValue)
        {
            int delta = mouseState.scrollWheelValue - m_prevScrollWheelValue;
            if (delta > 0)
                m_zoom *= 1.1f;
            else if (delta < 0)
                m_zoom /= 1.1f;
            if (m_zoom < 5.0f)
                m_zoom = 5.0f;
            if (m_zoom > 150.0f)
                m_zoom = 150.0f;
            m_prevScrollWheelValue = mouseState.scrollWheelValue;
        }

        if (mouseState.middleButton)
        {
            if (!m_prevMiddleButton)
            {
                m_dragStartMousePos = DirectX::SimpleMath::Vector2(static_cast<float>(mouseState.x), static_cast<float>(mouseState.y));
                m_dragStartCameraPos = m_cameraPos;
            }
            else
            {
                m_cameraPos = m_dragStartCameraPos - DirectX::SimpleMath::Vector2(static_cast<float>(mouseState.x) - m_dragStartMousePos.x,
                                                             static_cast<float>(mouseState.y) - m_dragStartMousePos.y);
            }
        }
        m_prevMiddleButton = mouseState.middleButton;

        float gx = (static_cast<float>(mouseState.x) + m_cameraPos.x - screenCenter.x) / m_zoom;
        float gy = (static_cast<float>(mouseState.y) + m_cameraPos.y - screenCenter.y) / m_zoom;
        int gridX = static_cast<int>(std::floor(gx));
        int gridY = static_cast<int>(std::floor(gy));

        if (gridX >= 0 && gridX < m_mapWidth && gridY >= 0 && gridY < m_mapHeight)
        {
            if (m_selectedTileId == TOOL_ENEMY_START)
            {
                if (clicked)
                {
                    m_editorEnemies[m_currentEnemyIdx].startPos =
                        DirectX::SimpleMath::Vector3(gridX * 4.0f, -2.0f + m_currentFloorIdx * 4.0f, -gridY * 4.0f);
                    m_editorEnemies[m_currentEnemyIdx].hasStart = true;
                }
                else if (rClicked)
                {
                    m_editorEnemies[m_currentEnemyIdx].hasStart = false;
                }
            }
            else if (m_selectedTileId == TOOL_ENEMY_ROUTE)
            {
                if (clicked)
                {
                    m_editorEnemies[m_currentEnemyIdx].checkpoints.push_back(
                        DirectX::SimpleMath::Vector3(gridX * 4.0f, -2.0f + m_currentFloorIdx * 4.0f, -gridY * 4.0f));
                }
                else if (rClicked)
                {
                    if (!m_editorEnemies[m_currentEnemyIdx].checkpoints.empty())
                    {
                        m_editorEnemies[m_currentEnemyIdx].checkpoints.pop_back();
                    }
                }
            }
            else
            {
                if (mouseState.leftButton)
                    m_grid3D[m_currentFloorIdx][gridY][gridX] = m_selectedTileId;
                else if (mouseState.rightButton)
                    m_grid3D[m_currentFloorIdx][gridY][gridX] = TILE_NONE;
            }
        }
    }
}

/**
 * @brief タイルIDに対応する描画用の色情報を取得する
 * @param tileId 判定するタイルのID
 * @return 描画用のColor構造体
 */
DirectX::SimpleMath::Color StageEditor::GetTileColor(int tileId) const
{
    switch (tileId)
    {
        case TILE_WALL:
            return DirectX::SimpleMath::Color(0.2f, 0.2f, 0.2f, 1.0f);
        case TILE_EXIT:
            return DirectX::SimpleMath::Color(0.0f, 1.0f, 0.0f, 1.0f);
        case TILE_STAIRS_N:
            return DirectX::SimpleMath::Color(0.8f, 1.0f, 0.0f, 1.0f);
        case TILE_STAIRS_E:
            return DirectX::SimpleMath::Color(1.0f, 0.8f, 0.0f, 1.0f);
        case TILE_STAIRS_S:
            return DirectX::SimpleMath::Color(1.0f, 0.5f, 0.0f, 1.0f);
        case TILE_STAIRS_W:
            return DirectX::SimpleMath::Color(1.0f, 0.2f, 0.0f, 1.0f);
        case TOOL_ENEMY_START:
            return DirectX::SimpleMath::Color(1.0f, 0.0f, 0.0f, 1.0f);
        case TOOL_ENEMY_ROUTE:
            return DirectX::SimpleMath::Color(1.0f, 0.0f, 1.0f, 1.0f);
        case TILE_NONE:
        default:
            return DirectX::SimpleMath::Color(0.8f, 0.8f, 0.8f, 1.0f);
    }
}

/**
 * @brief マップのグリッド状態と右側のサイドバーUIを描画します。
 * @param context ゲーム全体の共有データ
 */
void StageEditor::Render(GameContext& context)
{
    if (m_grid3D.empty() || !m_blankTexture)
        return;

    auto outputSize = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(outputSize.right - outputSize.left);
    float screenH = static_cast<float>(outputSize.bottom - outputSize.top);
    DirectX::SimpleMath::Vector2 screenCenter(screenW / 2.0f, screenH / 2.0f);

    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->NonPremultiplied(), m_states->PointClamp());

    float gap = m_zoom > 10.0f ? 1.5f : 0.0f;
    DirectX::SimpleMath::Vector2 innerScale(m_zoom - gap, m_zoom - gap);

    for (int y = 0; y < m_mapHeight; ++y)
    {
        for (int x = 0; x < m_mapWidth; ++x)
        {
            int tile = m_grid3D[m_currentFloorIdx][y][x];
            DirectX::SimpleMath::Color color = GetTileColor(tile);

            DirectX::SimpleMath::Vector2 pos = DirectX::SimpleMath::Vector2(x * m_zoom, y * m_zoom) - m_cameraPos + screenCenter;

            if (pos.x + m_zoom < 0 || pos.x > screenW - 260.0f || pos.y + m_zoom < 0 || pos.y > screenH)
                continue;

            m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, color, 0.0f, DirectX::SimpleMath::Vector2::Zero, innerScale);

            if (m_currentFloorIdx > 0)
            {
                int lowerTile = m_grid3D[m_currentFloorIdx - 1][y][x];
                if (lowerTile >= TILE_STAIRS_N && lowerTile <= TILE_STAIRS_W)
                {
                    DirectX::SimpleMath::Color lowerColor = GetTileColor(lowerTile);
                    lowerColor.w = 0.5f;

                    DirectX::SimpleMath::Vector2 onionScale = innerScale - DirectX::SimpleMath::Vector2(4, 4);
                    if (onionScale.x > 0 && onionScale.y > 0)
                    {
                        m_spriteBatch->Draw(m_blankTexture.Get(), pos + DirectX::SimpleMath::Vector2(2, 2), nullptr, lowerColor, 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, onionScale);

                        float thick = m_zoom * 0.2f;
                        if (thick < 2.0f)
                            thick = 2.0f;
                        DirectX::SimpleMath::Vector2 barPos = pos + DirectX::SimpleMath::Vector2(2, 2);
                        DirectX::SimpleMath::Vector2 barScale = onionScale;
                        if (lowerTile == TILE_STAIRS_N)
                        {
                            barScale.y = thick;
                        }
                        if (lowerTile == TILE_STAIRS_S)
                        {
                            barPos.y += onionScale.y - thick;
                            barScale.y = thick;
                        }
                        if (lowerTile == TILE_STAIRS_E)
                        {
                            barPos.x += onionScale.x - thick;
                            barScale.x = thick;
                        }
                        if (lowerTile == TILE_STAIRS_W)
                        {
                            barScale.x = thick;
                        }
                        m_spriteBatch->Draw(m_blankTexture.Get(), barPos, nullptr, DirectX::SimpleMath::Color(0.0f, 1.0f, 1.0f, 0.6f), 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, barScale);
                    }

                    if (tile == TILE_WALL)
                        m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, DirectX::SimpleMath::Color(1.0f, 0.0f, 0.0f, 0.6f), 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, innerScale);

                    if (m_font && m_zoom >= 30.0f)
                        m_font->DrawString(m_spriteBatch.get(), L"DOWN", pos + DirectX::SimpleMath::Vector2(2, 2),
                                           DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f));
                }
            }

            if (m_currentFloorIdx < static_cast<int>(m_grid3D.size()) - 1)
            {
                int upperTile = m_grid3D[m_currentFloorIdx + 1][y][x];
                if (upperTile >= TILE_STAIRS_N && upperTile <= TILE_STAIRS_W)
                {
                    DirectX::SimpleMath::Color upperColor = GetTileColor(upperTile);
                    upperColor.w = 0.5f;

                    DirectX::SimpleMath::Vector2 onionScale = innerScale - DirectX::SimpleMath::Vector2(4, 4);
                    if (onionScale.x > 0 && onionScale.y > 0)
                    {
                        m_spriteBatch->Draw(m_blankTexture.Get(), pos + DirectX::SimpleMath::Vector2(2, 2), nullptr, upperColor, 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, onionScale);

                        float thick = m_zoom * 0.2f;
                        if (thick < 2.0f)
                            thick = 2.0f;
                        DirectX::SimpleMath::Vector2 barPos = pos + DirectX::SimpleMath::Vector2(2, 2);
                        DirectX::SimpleMath::Vector2 barScale = onionScale;
                        if (upperTile == TILE_STAIRS_N)
                        {
                            barScale.y = thick;
                        }
                        if (upperTile == TILE_STAIRS_S)
                        {
                            barPos.y += onionScale.y - thick;
                            barScale.y = thick;
                        }
                        if (upperTile == TILE_STAIRS_E)
                        {
                            barPos.x += onionScale.x - thick;
                            barScale.x = thick;
                        }
                        if (upperTile == TILE_STAIRS_W)
                        {
                            barScale.x = thick;
                        }
                        m_spriteBatch->Draw(m_blankTexture.Get(), barPos, nullptr, DirectX::SimpleMath::Color(0.0f, 1.0f, 1.0f, 0.6f), 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, barScale);
                    }

                    if (tile == TILE_WALL)
                        m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, DirectX::SimpleMath::Color(1.0f, 0.0f, 0.0f, 0.6f), 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, innerScale);

                    if (m_font && m_zoom >= 30.0f)
                        m_font->DrawString(m_spriteBatch.get(), L"UP", pos + DirectX::SimpleMath::Vector2(2, m_zoom - 20.0f),
                                           DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f));
                }
            }

            if (tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W)
            {
                float thick = m_zoom * 0.2f;
                if (thick < 2.0f)
                    thick = 2.0f;

                DirectX::SimpleMath::Vector2 barPos = pos;
                DirectX::SimpleMath::Vector2 barScale = innerScale;

                if (tile == TILE_STAIRS_N)
                {
                    barScale.y = thick;
                }
                if (tile == TILE_STAIRS_S)
                {
                    barPos.y += innerScale.y - thick;
                    barScale.y = thick;
                }
                if (tile == TILE_STAIRS_E)
                {
                    barPos.x += innerScale.x - thick;
                    barScale.x = thick;
                }
                if (tile == TILE_STAIRS_W)
                {
                    barScale.x = thick;
                }

                m_spriteBatch->Draw(m_blankTexture.Get(), barPos, nullptr, DirectX::Colors::Cyan, 0.0f, DirectX::SimpleMath::Vector2::Zero, barScale);
            }
        }
    }

    for (size_t i = 0; i < m_editorEnemies.size(); ++i)
    {
        const auto& e = m_editorEnemies[i];
        bool isSelected = (static_cast<int>(i) == m_currentEnemyIdx);

        DirectX::SimpleMath::Color eColor = isSelected ? DirectX::SimpleMath::Color(1.0f, 0.0f, 0.0f, 1.0f) : DirectX::SimpleMath::Color(0.3f, 0.0f, 0.0f, 0.3f);

        if (e.hasStart)
        {
            float yOffset = -2.0f + m_currentFloorIdx * 4.0f;
            if (std::abs(e.startPos.y - yOffset) < 0.1f)
            {
                float gridX = e.startPos.x / 4.0f;
                float gridY = -e.startPos.z / 4.0f;
                DirectX::SimpleMath::Vector2 pos = DirectX::SimpleMath::Vector2(gridX * m_zoom, gridY * m_zoom) - m_cameraPos + screenCenter;

                if (isSelected)
                {
                    m_spriteBatch->Draw(m_blankTexture.Get(), pos - DirectX::SimpleMath::Vector2(2, 2), nullptr, DirectX::Colors::White, 0.0f,
                                        DirectX::SimpleMath::Vector2::Zero, innerScale + DirectX::SimpleMath::Vector2(4, 4));
                }

                m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, eColor, 0.0f, DirectX::SimpleMath::Vector2::Zero, innerScale);
                if (m_font)
                    m_font->DrawString(m_spriteBatch.get(), L"E", pos + DirectX::SimpleMath::Vector2(2, 2), DirectX::Colors::White);
            }
        }

        int cpNum = 1;
        for (const auto& cp : e.checkpoints)
        {
            float yOffset = -2.0f + m_currentFloorIdx * 4.0f;
            if (std::abs(cp.y - yOffset) < 0.1f)
            {
                float gridX = cp.x / 4.0f;
                float gridY = -cp.z / 4.0f;
                DirectX::SimpleMath::Vector2 pos = DirectX::SimpleMath::Vector2(gridX * m_zoom, gridY * m_zoom) - m_cameraPos + screenCenter;

                DirectX::SimpleMath::Color cpColor = isSelected ? DirectX::SimpleMath::Color(1.0f, 0.0f, 1.0f, 1.0f) : DirectX::SimpleMath::Color(0.3f, 0.0f, 0.3f, 0.3f);

                if (isSelected)
                {
                    m_spriteBatch->Draw(m_blankTexture.Get(), pos - DirectX::SimpleMath::Vector2(2, 2), nullptr, DirectX::Colors::White, 0.0f,
                                        DirectX::SimpleMath::Vector2::Zero, innerScale + DirectX::SimpleMath::Vector2(4, 4));
                }

                m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, cpColor, 0.0f, DirectX::SimpleMath::Vector2::Zero, innerScale);
                if (m_font)
                    m_font->DrawString(m_spriteBatch.get(), std::to_wstring(cpNum).c_str(), pos + DirectX::SimpleMath::Vector2(2, 2), DirectX::Colors::White);
            }
            cpNum++;
        }
    }

    float sidebarWidth = 260.0f;
    float sidebarX = screenW - sidebarWidth;
    m_spriteBatch->Draw(m_blankTexture.Get(), DirectX::SimpleMath::Vector2(sidebarX, 0), nullptr, DirectX::SimpleMath::Color(0.1f, 0.1f, 0.1f, 0.95f), 0.0f,
                        DirectX::SimpleMath::Vector2::Zero, DirectX::SimpleMath::Vector2(sidebarWidth, screenH));

    auto DrawButton = [&](float y, const wchar_t* text, bool highlight = false, float textOffsetX = 20.0f)
    {
        DirectX::SimpleMath::Color bgColor = highlight ? DirectX::SimpleMath::Color(0.3f, 0.5f, 0.8f, 1.0f) : DirectX::SimpleMath::Color(0.3f, 0.3f, 0.3f, 1.0f);
        m_spriteBatch->Draw(m_blankTexture.Get(), DirectX::SimpleMath::Vector2(sidebarX + 10, y), nullptr, bgColor, 0.0f, DirectX::SimpleMath::Vector2::Zero,
                            DirectX::SimpleMath::Vector2(sidebarWidth - 20, 25));

        if (m_font)
            m_font->DrawString(m_spriteBatch.get(), text, DirectX::SimpleMath::Vector2(sidebarX + textOffsetX, y + 4), DirectX::Colors::White);
    };

    DrawButton(20, L"[S] Save to JSON & CSV", false);
    DrawButton(55, L"[N] Add New Floor", false);

    if (m_font)
        m_font->DrawString(m_spriteBatch.get(), L"--- Select Floor ---", DirectX::SimpleMath::Vector2(sidebarX + 10, 90), DirectX::Colors::Yellow);

    float fy = 110;
    for (int i = 0; i < static_cast<int>(m_grid3D.size()); ++i)
    {
        std::wstring label = L"Floor " + std::to_wstring(i + 1);
        DrawButton(fy, label.c_str(), (m_currentFloorIdx == i));
        fy += 30;
    }

    if (m_font)
        m_font->DrawString(m_spriteBatch.get(), L"--- Tools ---", DirectX::SimpleMath::Vector2(sidebarX + 10, fy + 5), DirectX::Colors::Yellow);

    float ty = fy + 25;
    struct Tool
    {
        int id;
        const wchar_t* name;
    };
    std::vector<Tool> tools = {{TILE_WALL, L"Wall"},
                               {TILE_NONE, L"Floor (Eraser)"},
                               {TILE_EXIT, L"Exit Point"},
                               {TILE_STAIRS_N, L"Stair N (Up)"},
                               {TILE_STAIRS_E, L"Stair E (Right)"},
                               {TILE_STAIRS_S, L"Stair S (Down)"},
                               {TILE_STAIRS_W, L"Stair W (Left)"},
                               {TOOL_ENEMY_START, L"Enemy Start"},
                               {TOOL_ENEMY_ROUTE, L"Enemy Route"}};

    for (const auto& t : tools)
    {
        DrawButton(ty, t.name, (m_selectedTileId == t.id), 45.0f);
        m_spriteBatch->Draw(m_blankTexture.Get(), DirectX::SimpleMath::Vector2(sidebarX + 15, ty + 5), nullptr, GetTileColor(t.id), 0.0f,
                            DirectX::SimpleMath::Vector2::Zero, DirectX::SimpleMath::Vector2(20, 15));
        ty += 30;
    }

    if (m_font)
        m_font->DrawString(m_spriteBatch.get(), L"--- Map Size ---", DirectX::SimpleMath::Vector2(sidebarX + 10, ty + 5), DirectX::Colors::Yellow);

    float sy = ty + 25;
    std::wstring wText = L"[+] Width: " + std::to_wstring(m_mapWidth) + L"  [-]";
    DrawButton(sy, wText.c_str(), false);
    std::wstring hText = L"[+] Height: " + std::to_wstring(m_mapHeight) + L" [-]";
    DrawButton(sy + 30, hText.c_str(), false);

    if (m_font)
        m_font->DrawString(m_spriteBatch.get(), L"--- Enemies ---", DirectX::SimpleMath::Vector2(sidebarX + 10, sy + 60), DirectX::Colors::Yellow);

    float ey = sy + 80;
    std::wstring eText = L"[<] Enemy " + std::to_wstring(m_currentEnemyIdx + 1) + L" [>]";
    DrawButton(ey, eText.c_str(), false);
    DrawButton(ey + 30, L"[+] Add New Enemy", false);
    DrawButton(ey + 60, L"[-] Delete Enemy", false);

    if (m_debugTimer > 0.0f && m_font)
    {
        float alpha = std::min(m_debugTimer, 1.0f);
        m_font->DrawString(m_spriteBatch.get(), m_debugMessage.c_str(), DirectX::SimpleMath::Vector2(20.0f, screenH - 40.0f),
                           DirectX::SimpleMath::Color(0.2f, 1.0f, 0.2f, alpha));
    }

    m_spriteBatch->End();
}