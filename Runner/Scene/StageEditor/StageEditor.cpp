#include "pch.h"
#include "StageEditor.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <Mouse.h>
#include <Keyboard.h>
#include <nlohmann/json.hpp>

/**
 * @brief StageEditorクラスのコンストラクタ。内部のカメラ座標を初期化する
 */
StageEditor::StageEditor()
    : m_cameraPos(0.0f, 0.0f)
    , m_font(nullptr), m_blankTexture(nullptr)
    , m_debugMessage(L""), m_debugTimer(0.0f)
{
}

/**
 * @brief エディタの描画に必要なスプライトバッチ、フォント、テクスチャを初期化する
 * @param device リソース生成用のDirect3Dデバイス
 * @param context デバイスコンテキスト
 */
void StageEditor::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context);
    m_states = std::make_unique<DirectX::CommonStates>(device);

    // タイル・ボタン・マーカーなど単色矩形を描画するための1x1白テクスチャを生成
    CreateBlankTexture(device);

    // 実行環境ごとの配置差を吸収するため、候補パスを順に探して最初に見つかったフォントを採用
    const wchar_t* fontPaths[] = {L"Resources/font/SegoeUI_18.spritefont" };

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

    // 起動直後のホイール値で意図せずズームが走らないよう現在値を基準として保存
    m_prevScrollWheelValue = DirectX::Mouse::Get().GetState().scrollWheelValue;
    m_zoom = 24.0f;
    m_mapWidth = DEFAULT_MAP_WIDTH;
    m_mapHeight = DEFAULT_MAP_HEIGHT;

    // マップ全体の中央をカメラの初期位置に設定
    m_cameraPos = DirectX::SimpleMath::Vector2(m_mapWidth * m_zoom / 2.0f, m_mapHeight * m_zoom / 2.0f);

    // JSON読み込み前でも安全に描画・操作できるよう、空の1階と敵1体分のスロットを用意
    m_grid3D.clear();
    m_grid3D.emplace_back(m_mapHeight, std::vector<int>(m_mapWidth, TILE_NONE));
    m_csvPaths = {"Resources/Map/Floor_1.csv"};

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
 * @brief 画面左下に一時的に表示するデバッグメッセージを設定する
 * @param message 表示するメッセージ
 * @param duration 表示時間
 */
void StageEditor::SetDebugMessage(const std::wstring& message, float duration)
{
    m_debugMessage = message;
    m_debugTimer = duration;
}

/**
 * @brief JSONファイルからマップの構成データと各階層のCSVを読み込む
 * 
 * @param jsonPath 読み込むJSONファイルのパス
 * @param mapIndex 編集対象とするマップの配列インデックス
 */
void StageEditor::LoadMapData(const std::string& jsonPath, int mapIndex)
{
    std::ifstream file(jsonPath);
    if (!file.is_open())
    {
        SetDebugMessage(L"Failed to open JSON!");
        return;
    }

    nlohmann::json j;
    file >> j;

    // 想定外のJSON構造や範囲外インデックスによる例外を防止
    if (!j.contains("maps") || !j["maps"].is_array() || mapIndex < 0 || mapIndex >= static_cast<int>(j["maps"].size()))
    {
        SetDebugMessage(L"Invalid map index in JSON!");
        return;
    }

    // 保存時に同じJSON・対象インデックスへ書き戻せるよう保持
    m_jsonPath = jsonPath;
    m_mapIndex = mapIndex;

    const auto& mapObj = j["maps"][mapIndex];

    // 各階層CSVのパス一覧を取得
    m_csvPaths.clear();
    if (mapObj.contains("csvPaths") && mapObj["csvPaths"].is_array())
    {
        for (const auto& path : mapObj["csvPaths"])
            m_csvPaths.push_back(path);
    }

    // 敵の初期位置と巡回チェックポイント一覧を取得
    m_editorEnemies.clear();
    if (mapObj.contains("enemies") && mapObj["enemies"].is_array())
    {
        for (const auto& eObj : mapObj["enemies"])
        {
            EditorEnemyData eData;
            eData.startPos = {eObj["start"]["x"], eObj["start"]["y"], eObj["start"]["z"]};
            eData.hasStart = true;
            if (eObj.contains("checkpoints") && eObj["checkpoints"].is_array())
            {
                for (const auto& cp : eObj["checkpoints"])
                {
                    eData.checkpoints.push_back(DirectX::SimpleMath::Vector3(cp["x"], cp["y"], cp["z"]));
                }
            }
            m_editorEnemies.push_back(eData);
        }
    }

    // 敵が0体だとUI選択時に範囲外アクセスになるため、未配置のダミー1体分を確保
    if (m_editorEnemies.empty())
        m_editorEnemies.push_back(EditorEnemyData());
    m_currentEnemyIdx = 0;

    m_grid3D.clear();
    m_grid3D.resize(m_csvPaths.size());

    // 読み込み前にサイズをリセットし、実データより大きくならないようにする
    m_mapWidth = 0;
    m_mapHeight = 0;

    for (size_t floorIdx = 0; floorIdx < m_csvPaths.size(); ++floorIdx)
    {
        LoadCSV(static_cast<int>(floorIdx), m_csvPaths[floorIdx]);
    }

    // すべてのCSVが空または未登録の場合のみデフォルトサイズにフォールバック
    if (m_mapWidth == 0)
        m_mapWidth = DEFAULT_MAP_WIDTH;
    if (m_mapHeight == 0)
        m_mapHeight = DEFAULT_MAP_HEIGHT;

    // 階層が1つもなければ空の1階を生成、ある場合は全階層を最大サイズに揃えて矩形化
    if (m_grid3D.empty())
        AddNewFloor();
    else
        ResizeMap();

    m_currentFloorIdx = 0;
    m_cameraPos = DirectX::SimpleMath::Vector2(m_mapWidth * m_zoom / 2.0f, m_mapHeight * m_zoom / 2.0f);
}

/**
 * @brief 右端と下端の余白を切り詰め、CSVとJSONを更新して保存する
 * 
 * @param jsonPath 保存先のJSONファイルのパス
 * @param mapIndex 上書き対象とするマップの配列インデックス
 */
void StageEditor::SaveMapData(const std::string& jsonPath, int mapIndex)
{
    // 他マップやエディタ管理外のキーを残すため、先に既存JSONを読み込む
    std::ifstream inFile(jsonPath);
    if (!inFile.is_open())
    {
        SetDebugMessage(L"Save Failed: JSON Open Error");
        return;
    }

    nlohmann::json j;
    inFile >> j;
    inFile.close();

    if (!j.contains("maps") || !j["maps"].is_array() || mapIndex < 0 || mapIndex >= static_cast<int>(j["maps"].size()))
    {
        SetDebugMessage(L"Save Failed: Invalid Map Index");
        return;
    }

    // 左端・上端のワールド座標基準を維持しつつ、不要な右端・下端の0を削除
    TrimMap();

    for (size_t floorIdx = 0; floorIdx < m_csvPaths.size(); ++floorIdx)
    {
        SaveCSV(static_cast<int>(floorIdx), m_csvPaths[floorIdx]);
    }

    // 対象マップのcsvPathsとenemiesのみ最新の編集内容で置き換える
    auto& mapObj = j["maps"][mapIndex];
    mapObj["csvPaths"] = nlohmann::json::array();
    for (const auto& path : m_csvPaths)
        mapObj["csvPaths"].push_back(path);

    mapObj["enemies"] = nlohmann::json::array();
    for (const auto& e : m_editorEnemies)
    {
        // 初期位置が未設定の敵スロットは保存対象外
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
    if (!outFile.is_open())
    {
        SetDebugMessage(L"Save Failed: JSON Write Error");
        return;
    }

    // 差分確認しやすいようインデントで整形して出力
    outFile << j.dump(4);

    // セーブ完了とトリム後のサイズを表示
    SetDebugMessage(L"Save Completed! (" + std::to_wstring(m_mapWidth) + L"x" + std::to_wstring(m_mapHeight) + L")");
}

/**
 * @brief 指定されたパスのCSVファイルを読み込み、指定の階層のグリッドデータとして展開する
 * 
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
                // 空白・タブ・CRLFの'\r'のみの空セルは数値変換エラー防止のためスキップ
                if (cell.find_first_not_of(" \t\r") != std::string::npos)
                    row.push_back(std::stoi(cell));
            }
            // 空行は無視して詰める
            if (!row.empty())
                grid2D.push_back(row);
        }
    }

    // 先頭行だけでなく全行の最大列数からマップ幅を算出する
    for (const auto& row : grid2D)
    {
        m_mapWidth = std::max(m_mapWidth, static_cast<int>(row.size()));
    }
    m_mapHeight = std::max(m_mapHeight, static_cast<int>(grid2D.size()));

    m_grid3D[floorIdx] = std::move(grid2D);
}

/**
 * @brief 指定の階層のグリッドデータをカンマ区切りの文字列に変換し、CSVファイルとして保存する
 * 
 * @param floorIdx 保存対象となる階層のインデックス
 * @param path 保存先のCSVファイルパス
 */
void StageEditor::SaveCSV(int floorIdx, const std::string& path)
{
    if (floorIdx < 0 || floorIdx >= static_cast<int>(m_grid3D.size()))
        return;

    std::ofstream file(path);
    if (!file.is_open())
        return;

    // 1行ごとにカンマ区切りで書き出し、行末の余分なカンマは出力しない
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
 * @brief マップに新しい階層を追加し、重複しないCSVパスを割り当る
 */
void StageEditor::AddNewFloor()
{
    // 途中階層を削除した後に追加してもパスが重複しないよう、1番から未使用の連番を探す
    int floorNum = 1;
    std::string newPath;
    while (true)
    {
        newPath = "Resources/Map/Floor_" + std::to_string(floorNum) + ".csv";
        if (std::find(m_csvPaths.begin(), m_csvPaths.end(), newPath) == m_csvPaths.end())
            break;
        ++floorNum;
    }

    // 現在のマップサイズと同じ空グリッドを追加し、すぐ編集できるよう新階層へ切り替える
    m_csvPaths.push_back(newPath);
    m_grid3D.emplace_back(m_mapHeight, std::vector<int>(m_mapWidth, TILE_NONE));
    m_currentFloorIdx = static_cast<int>(m_grid3D.size()) - 1;
}

/**
 * @brief 現在選択中の階層をエディタ上のリストから削除する
 */
void StageEditor::DeleteCurrentFloor()
{
    // 0階層になるとエディタが無効状態になるため、最後の1階層は削除させない
    if (m_grid3D.size() <= 1)
    {
        SetDebugMessage(L"Cannot delete the last floor");
        return;
    }

    // 誤操作時に復元できるようディスク上のCSVは消さず、リストとメモリ上からのみ除外
    m_csvPaths.erase(m_csvPaths.begin() + m_currentFloorIdx);
    m_grid3D.erase(m_grid3D.begin() + m_currentFloorIdx);

    // 末尾階層を削除した際に選択インデックスが範囲外にならないよう補正
    if (m_currentFloorIdx >= static_cast<int>(m_grid3D.size()))
        m_currentFloorIdx = static_cast<int>(m_grid3D.size()) - 1;

    SetDebugMessage(L"Floor Deleted (Save to apply)");
}

/**
 * @brief マップ全体の配列サイズを変更し、すべての階層の幅と高さを同期させる
 */
void StageEditor::ResizeMap()
{
    // 拡張時はTILE_NONEで埋め、縮小時は末尾側を切り捨てる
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
 * @brief 左端・上端を維持したまま、全階層共通で不要な右端・下端の0を切り詰める
 */
void StageEditor::TrimMap()
{
    // 左端・上端を詰めるとワールド座標や階層間の階段位置がズレるため、最大座標のみ求める
    int maxX = 0;
    int maxY = 0;

    for (const auto& grid : m_grid3D)
    {
        for (size_t y = 0; y < grid.size(); ++y)
        {
            for (size_t x = 0; x < grid[y].size(); ++x)
            {
                if (grid[y][x] != TILE_NONE)
                {
                    maxX = std::max(maxX, static_cast<int>(x));
                    maxY = std::max(maxY, static_cast<int>(y));
                }
            }
        }
    }

    // 全マスが0の場合でも最小1x1を確保するため +1 したサイズでリサイズ
    m_mapWidth = maxX + 1;
    m_mapHeight = maxY + 1;
    ResizeMap();
}

/**
 * @brief マウス操作やサイドバーのUI入力、カメラ移動、敵の配置と削除などを更新する
 * 
 * @param context ゲーム全体の共有データ
 */
void StageEditor::Update(GameContext& context)
{
    if (m_grid3D.empty())
        return;

    // デバッグメッセージ用のタイマー更新
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());
    if (m_debugTimer > 0.0f)
        m_debugTimer -= dt;

    auto mouseState = DirectX::Mouse::Get().GetState();
    auto kbState = DirectX::Keyboard::Get().GetState();

    // 押しっぱなしではなく「押した瞬間」を判定
    bool clicked = mouseState.leftButton && !m_prevLeftButton;
    bool rClicked = mouseState.rightButton && !m_prevRightButton;

    // キーボードショートカット
    if (kbState.S && !m_prevS)
    {
        SaveMapData(m_jsonPath, m_mapIndex);
    }
    if (kbState.N && !m_prevN)
    {
        AddNewFloor();
    }
    if (kbState.T && !m_prevT)
    {
        TrimMap();
        SetDebugMessage(L"Trimmed: " + std::to_wstring(m_mapWidth) + L"x" + std::to_wstring(m_mapHeight));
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

    // 次フレームのエッジ検出用に現在の入力状態を保存
    m_prevS = kbState.S;
    m_prevN = kbState.N;
    m_prevT = kbState.T;
    m_prevQ = kbState.Q;
    m_prevE = kbState.E;

    m_prevLeftButton = mouseState.leftButton;
    m_prevRightButton = mouseState.rightButton;

    // 画面サイズから中心座標と右サイドバーの左端X座標を算出
    auto outputSize = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(outputSize.right - outputSize.left);
    float screenH = static_cast<float>(outputSize.bottom - outputSize.top);
    DirectX::SimpleMath::Vector2 screenCenter(screenW / 2.0f, screenH / 2.0f);

    float sidebarX = screenW - SIDEBAR_WIDTH;

    if (mouseState.x > sidebarX)
    {
        // サイドバー領域のボタンクリック判定
        if (clicked)
        {
            float mx = static_cast<float>(mouseState.x);
            float my = static_cast<float>(mouseState.y);

            // [S] Save (Auto Trim) ボタン
            if (my >= 20.0f && my <= 45.0f)
            {
                SaveMapData(m_jsonPath, m_mapIndex);
                return;
            }
            // Add / Del Floorボタン
            if (my >= 55.0f && my <= 80.0f)
            {
                if (mx >= sidebarX + 10.0f && mx <= sidebarX + 126.0f)
                    AddNewFloor();
                else if (mx >= sidebarX + 134.0f && mx <= sidebarX + 250.0f)
                    DeleteCurrentFloor();
                return;
            }

            // 階層選択ボタン群
            float fy = 110.0f;
            for (int i = 0; i < static_cast<int>(m_grid3D.size()); ++i)
            {
                if (my >= fy && my <= fy + BUTTON_HEIGHT)
                {
                    m_currentFloorIdx = i;
                    return;
                }
                fy += 30.0f;
            }

            // タイル・敵ツール選択ボタン群
            float ty = fy + 25.0f;
            int tools[] = {TILE_WALL,     TILE_NONE,     TILE_EXIT,        TILE_STAIRS_N,   TILE_STAIRS_E,
                           TILE_STAIRS_S, TILE_STAIRS_W, TOOL_ENEMY_START, TOOL_ENEMY_ROUTE};
            for (int i = 0; i < 9; ++i)
            {
                if (my >= ty && my <= ty + BUTTON_HEIGHT)
                {
                    m_selectedTileId = tools[i];
                    return;
                }
                ty += 30.0f;
            }

            // マップサイズ変更ボタン
            float sy = ty + 25.0f;
            if (my >= sy && my <= sy + BUTTON_HEIGHT)
            {
                if (mx < sidebarX + 130.0f)
                    m_mapWidth++;
                else if (m_mapWidth > 1)
                    m_mapWidth--;
                ResizeMap();
                return;
            }
            if (my >= sy + 30.0f && my <= sy + 55.0f)
            {
                if (mx < sidebarX + 130.0f)
                    m_mapHeight++;
                else if (m_mapHeight > 1)
                    m_mapHeight--;
                ResizeMap();
                return;
            }

            // 敵操作ボタン群
            float ey = sy + 80.0f;
            if (my >= ey && my <= ey + BUTTON_HEIGHT)
            {
                // 左端付近で前の敵、右端付近で次の敵へ切り替え
                if (mx < sidebarX + 80.0f && m_currentEnemyIdx > 0)
                    m_currentEnemyIdx--;
                else if (mx > sidebarX + 180.0f && m_currentEnemyIdx < static_cast<int>(m_editorEnemies.size()) - 1)
                    m_currentEnemyIdx++;
            }
            else if (my >= ey + 30.0f && my <= ey + 55.0f)
            {
                m_editorEnemies.push_back(EditorEnemyData());
                m_currentEnemyIdx = static_cast<int>(m_editorEnemies.size()) - 1;
            }
            else if (my >= ey + 60.0f && my <= ey + 85.0f)
            {
                // 最後の1体を消した場合も未配置の空スロットを1つ残す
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
        // マップキャンバス領域のカメラ・編集操作

        // マウスホイールによるズーム
        if (mouseState.scrollWheelValue != m_prevScrollWheelValue)
        {
            int delta = mouseState.scrollWheelValue - m_prevScrollWheelValue;
            if (delta > 0)
                m_zoom *= 1.1f;
            else if (delta < 0)
                m_zoom /= 1.1f;
            m_zoom = std::clamp(m_zoom, 5.0f, 150.0f);
            m_prevScrollWheelValue = mouseState.scrollWheelValue;
        }

        // 中ボタンドラッグによるカメラ平行移動
        if (mouseState.middleButton)
        {
            if (!m_prevMiddleButton)
            {
                m_dragStartMousePos =
                    DirectX::SimpleMath::Vector2(static_cast<float>(mouseState.x), static_cast<float>(mouseState.y));
                m_dragStartCameraPos = m_cameraPos;
            }
            else
            {
                // マウス移動方向と逆にカメラ座標を動かしてキャンバスを掴んで引く操作感にする
                m_cameraPos = m_dragStartCameraPos -
                              DirectX::SimpleMath::Vector2(static_cast<float>(mouseState.x) - m_dragStartMousePos.x,
                                                           static_cast<float>(mouseState.y) - m_dragStartMousePos.y);
            }
        }
        m_prevMiddleButton = mouseState.middleButton;

        // 画面座標をグリッドのマス番号へ逆変換
        float gx = (static_cast<float>(mouseState.x) + m_cameraPos.x - screenCenter.x) / m_zoom;
        float gy = (static_cast<float>(mouseState.y) + m_cameraPos.y - screenCenter.y) / m_zoom;
        int gridX = static_cast<int>(std::floor(gx));
        int gridY = static_cast<int>(std::floor(gy));

        if (gridX >= 0 && gridX < m_mapWidth && gridY >= 0 && gridY < m_mapHeight)
        {
            // グリッド座標から3Dワールド座標へ変換（エディタのY軸下向きがワールドの-Z方向）
            DirectX::SimpleMath::Vector3 worldPos(
                gridX * TILE_WORLD_SIZE, FLOOR_BASE_Y + m_currentFloorIdx * TILE_WORLD_SIZE, -gridY * TILE_WORLD_SIZE);

            if (m_selectedTileId == TOOL_ENEMY_START)
            {
                // 左クリックで配置、右クリックで初期位置を解除
                if (clicked)
                {
                    m_editorEnemies[m_currentEnemyIdx].startPos = worldPos;
                    m_editorEnemies[m_currentEnemyIdx].hasStart = true;
                }
                else if (rClicked)
                {
                    m_editorEnemies[m_currentEnemyIdx].hasStart = false;
                }
            }
            else if (m_selectedTileId == TOOL_ENEMY_ROUTE)
            {
                // 左クリックで末尾へ追加、右クリックで直近のチェックポイントを1つ削除
                if (clicked)
                {
                    m_editorEnemies[m_currentEnemyIdx].checkpoints.push_back(worldPos);
                }
                else if (rClicked)
                {
                    if (!m_editorEnemies[m_currentEnemyIdx].checkpoints.empty())
                        m_editorEnemies[m_currentEnemyIdx].checkpoints.pop_back();
                }
            }
            else
            {
                // 通常タイルはドラッグで連続塗り
                if (mouseState.leftButton)
                    m_grid3D[m_currentFloorIdx][gridY][gridX] = m_selectedTileId;
                else if (mouseState.rightButton)
                    m_grid3D[m_currentFloorIdx][gridY][gridX] = TILE_NONE;
            }
        }
    }
}

/**
 * @brief タイルIDに対応する描画用の色情報を取得
 * 
 * @param tileId 判定するタイルのID
 * 
 * @return 描画用のColor構造体
 */
DirectX::SimpleMath::Color StageEditor::GetTileColor(int tileId) const
{
    switch (tileId)
    {
        case TILE_WALL:
            return DirectX::SimpleMath::Color(0.2f, 0.2f, 0.2f, 1.0f); // 濃いグレー
        case TILE_EXIT:
            return DirectX::SimpleMath::Color(0.0f, 1.0f, 0.0f, 1.0f); // 緑
        case TILE_STAIRS_N:
            return DirectX::SimpleMath::Color(0.8f, 1.0f, 0.0f, 1.0f); // 黄緑
        case TILE_STAIRS_E:
            return DirectX::SimpleMath::Color(1.0f, 0.8f, 0.0f, 1.0f); // 黄
        case TILE_STAIRS_S:
            return DirectX::SimpleMath::Color(1.0f, 0.5f, 0.0f, 1.0f); // 橙
        case TILE_STAIRS_W:
            return DirectX::SimpleMath::Color(1.0f, 0.2f, 0.0f, 1.0f); // 赤橙
        case TOOL_ENEMY_START:
            return DirectX::SimpleMath::Color(1.0f, 0.0f, 0.0f, 1.0f); // 赤
        case TOOL_ENEMY_ROUTE:
            return DirectX::SimpleMath::Color(1.0f, 0.0f, 1.0f, 1.0f); // マゼンタ
        case TILE_NONE:
        default:
            return DirectX::SimpleMath::Color(0.8f, 0.8f, 0.8f, 1.0f); // 薄いグレー
    }
}

/**
 * @brief マップのグリッド状態と右側のサイドバーUIを描画する
 * 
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
    float sidebarX = screenW - SIDEBAR_WIDTH;

    // タイル境界が滲まないようPointClampサンプラーと非乗算アルファで描画
    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->NonPremultiplied(), m_states->PointClamp());

    // ズームが大きい時のみマス間に細い隙間を空けてグリッド線代わりにする
    float gap = m_zoom > 10.0f ? 1.5f : 0.0f;
    DirectX::SimpleMath::Vector2 innerScale(m_zoom - gap, m_zoom - gap);

    // 階段タイルの上端・下端・左端・右端へ進行方向のバーを描画する共通処理
    auto drawStairBar = [&](int stairTile, const DirectX::SimpleMath::Vector2& basePos,
                            const DirectX::SimpleMath::Vector2& baseScale, const DirectX::SimpleMath::Color& barColor)
    {
        float thick = std::max(m_zoom * 0.2f, 2.0f);
        DirectX::SimpleMath::Vector2 barPos = basePos;
        DirectX::SimpleMath::Vector2 barScale = baseScale;

        if (stairTile == TILE_STAIRS_N)
            barScale.y = thick;
        else if (stairTile == TILE_STAIRS_S)
        {
            barPos.y += baseScale.y - thick;
            barScale.y = thick;
        }
        else if (stairTile == TILE_STAIRS_E)
        {
            barPos.x += baseScale.x - thick;
            barScale.x = thick;
        }
        else if (stairTile == TILE_STAIRS_W)
            barScale.x = thick;

        m_spriteBatch->Draw(m_blankTexture.Get(), barPos, nullptr, barColor, 0.0f, DirectX::SimpleMath::Vector2::Zero,
                            barScale);
    };

    // マップグリッド本体の描画
    for (int y = 0; y < m_mapHeight; ++y)
    {
        for (int x = 0; x < m_mapWidth; ++x)
        {
            int tile = m_grid3D[m_currentFloorIdx][y][x];
            DirectX::SimpleMath::Color color = GetTileColor(tile);

            DirectX::SimpleMath::Vector2 pos =
                DirectX::SimpleMath::Vector2(x * m_zoom, y * m_zoom) - m_cameraPos + screenCenter;

            // 画面外およびサイドバーの裏側に完全に隠れるマスは描画をスキップ
            if (pos.x + m_zoom < 0 || pos.x > sidebarX || pos.y + m_zoom < 0 || pos.y > screenH)
                continue;

            m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, color, 0.0f, DirectX::SimpleMath::Vector2::Zero,
                                innerScale);

            // 下の階の階段オニオンスキン表示（半透明で重ねて上下の接続を確認）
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
                        DirectX::SimpleMath::Vector2 onionPos = pos + DirectX::SimpleMath::Vector2(2, 2);
                        m_spriteBatch->Draw(m_blankTexture.Get(), onionPos, nullptr, lowerColor, 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, onionScale);
                        drawStairBar(lowerTile, onionPos, onionScale,
                                     DirectX::SimpleMath::Color(0.0f, 1.0f, 1.0f, 0.6f));
                    }

                    // 下階から上がる階段の真上が壁で塞がっている場合は赤く警告表示
                    if (tile == TILE_WALL)
                        m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr,
                                            DirectX::SimpleMath::Color(1.0f, 0.0f, 0.0f, 0.6f), 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, innerScale);

                    // マスが十分大きい時だけ方向ラベルを描画
                    if (m_font && m_zoom >= 30.0f)
                        m_font->DrawString(m_spriteBatch.get(), L"DOWN", pos + DirectX::SimpleMath::Vector2(2, 2),
                                           DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f));
                }
            }

            // 上の階の階段オニオンスキン表示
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
                        DirectX::SimpleMath::Vector2 onionPos = pos + DirectX::SimpleMath::Vector2(2, 2);
                        m_spriteBatch->Draw(m_blankTexture.Get(), onionPos, nullptr, upperColor, 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, onionScale);
                        drawStairBar(upperTile, onionPos, onionScale,
                                     DirectX::SimpleMath::Color(0.0f, 1.0f, 1.0f, 0.6f));
                    }

                    // 上階の階段の真下が壁で塞がっている場合も赤く警告表示
                    if (tile == TILE_WALL)
                        m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr,
                                            DirectX::SimpleMath::Color(1.0f, 0.0f, 0.0f, 0.6f), 0.0f,
                                            DirectX::SimpleMath::Vector2::Zero, innerScale);

                    if (m_font && m_zoom >= 30.0f)
                        m_font->DrawString(m_spriteBatch.get(), L"UP",
                                           pos + DirectX::SimpleMath::Vector2(2, m_zoom - 20.0f),
                                           DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f));
                }
            }

            // 現在階層の階段方向バー表示
            if (tile >= TILE_STAIRS_N && tile <= TILE_STAIRS_W)
            {
                drawStairBar(tile, pos, innerScale, DirectX::SimpleMath::Color(0.0f, 1.0f, 1.0f, 1.0f));
            }
        }
    }

    // 敵の初期位置・巡回ルートの描画
    // 現在階層のワールドY座標
    float yOffset = FLOOR_BASE_Y + m_currentFloorIdx * TILE_WORLD_SIZE;
    for (size_t i = 0; i < m_editorEnemies.size(); ++i)
    {
        const auto& e = m_editorEnemies[i];
        bool isSelected = (static_cast<int>(i) == m_currentEnemyIdx);

        // 選択中の敵は白枠＋不透明で強調し、他の敵は半透明にして見分けやすくする
        DirectX::SimpleMath::Color eColor = isSelected ? DirectX::SimpleMath::Color(1.0f, 0.0f, 0.0f, 1.0f)
                                                       : DirectX::SimpleMath::Color(0.3f, 0.0f, 0.0f, 0.3f);

        // 初期位置（E）の描画
        if (e.hasStart && std::abs(e.startPos.y - yOffset) < 0.1f)
        {
            float gridX = e.startPos.x / TILE_WORLD_SIZE;
            float gridY = -e.startPos.z / TILE_WORLD_SIZE;
            DirectX::SimpleMath::Vector2 pos =
                DirectX::SimpleMath::Vector2(gridX * m_zoom, gridY * m_zoom) - m_cameraPos + screenCenter;

            if (isSelected)
            {
                m_spriteBatch->Draw(m_blankTexture.Get(), pos - DirectX::SimpleMath::Vector2(2, 2), nullptr,
                                    DirectX::Colors::White, 0.0f, DirectX::SimpleMath::Vector2::Zero,
                                    innerScale + DirectX::SimpleMath::Vector2(4, 4));
            }

            m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, eColor, 0.0f, DirectX::SimpleMath::Vector2::Zero,
                                innerScale);
            if (m_font)
                m_font->DrawString(m_spriteBatch.get(), L"E", pos + DirectX::SimpleMath::Vector2(2, 2),
                                   DirectX::Colors::White);
        }

        // 巡回チェックポイントの描画
        int cpNum = 1;
        for (const auto& cp : e.checkpoints)
        {
            if (std::abs(cp.y - yOffset) < 0.1f)
            {
                float gridX = cp.x / TILE_WORLD_SIZE;
                float gridY = -cp.z / TILE_WORLD_SIZE;
                DirectX::SimpleMath::Vector2 pos =
                    DirectX::SimpleMath::Vector2(gridX * m_zoom, gridY * m_zoom) - m_cameraPos + screenCenter;

                DirectX::SimpleMath::Color cpColor = isSelected ? DirectX::SimpleMath::Color(1.0f, 0.0f, 1.0f, 1.0f)
                                                                : DirectX::SimpleMath::Color(0.3f, 0.0f, 0.3f, 0.3f);

                if (isSelected)
                {
                    m_spriteBatch->Draw(m_blankTexture.Get(), pos - DirectX::SimpleMath::Vector2(2, 2), nullptr,
                                        DirectX::Colors::White, 0.0f, DirectX::SimpleMath::Vector2::Zero,
                                        innerScale + DirectX::SimpleMath::Vector2(4, 4));
                }

                m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, cpColor, 0.0f,
                                    DirectX::SimpleMath::Vector2::Zero, innerScale);
                if (m_font)
                    m_font->DrawString(m_spriteBatch.get(), std::to_wstring(cpNum).c_str(),
                                       pos + DirectX::SimpleMath::Vector2(2, 2), DirectX::Colors::White);
            }
            cpNum++;
        }
    }

    // サイドバーUIの描画
    m_spriteBatch->Draw(m_blankTexture.Get(), DirectX::SimpleMath::Vector2(sidebarX, 0), nullptr,
                        DirectX::SimpleMath::Color(0.1f, 0.1f, 0.1f, 0.95f), 0.0f, DirectX::SimpleMath::Vector2::Zero,
                        DirectX::SimpleMath::Vector2(SIDEBAR_WIDTH, screenH));

    // 任意の位置・幅のボタンを描画するヘルパー
    auto DrawButtonRect = [&](float x, float y, float w, const wchar_t* text, bool highlight = false,
                              float textOffsetX = 12.0f,
                              DirectX::SimpleMath::Color customBg = DirectX::SimpleMath::Color(0.3f, 0.3f, 0.3f, 1.0f))
    {
        DirectX::SimpleMath::Color bgColor = highlight ? DirectX::SimpleMath::Color(0.3f, 0.5f, 0.8f, 1.0f) : customBg;
        m_spriteBatch->Draw(m_blankTexture.Get(), DirectX::SimpleMath::Vector2(x, y), nullptr, bgColor, 0.0f,
                            DirectX::SimpleMath::Vector2::Zero, DirectX::SimpleMath::Vector2(w, BUTTON_HEIGHT));

        if (m_font)
            m_font->DrawString(m_spriteBatch.get(), text, DirectX::SimpleMath::Vector2(x + textOffsetX, y + 4.0f),
                               DirectX::Colors::White);
    };

    // サイドバー全幅のボタンを描画するラッパー
    auto DrawButton = [&](float y, const wchar_t* text, bool highlight = false, float textOffsetX = 10.0f)
    {
        DrawButtonRect(sidebarX + BUTTON_PADDING_X, y, SIDEBAR_WIDTH - BUTTON_PADDING_X * 2.0f, text, highlight,
                       textOffsetX);
    };

    // 保存・階層追加/削除ボタン
    DrawButton(20.0f, L"[S] Save (Auto Trim)", false, 10.0f);
    DrawButtonRect(sidebarX + 10.0f, 55.0f, 116.0f, L"[N] Add", false, 12.0f);
    DrawButtonRect(sidebarX + 134.0f, 55.0f, 116.0f, L"Del Floor", false, 12.0f,
                   DirectX::SimpleMath::Color(0.55f, 0.2f, 0.2f, 1.0f));

    // 階層選択ボタン一覧
    if (m_font)
        m_font->DrawString(m_spriteBatch.get(), L"--- Select Floor ---",
                           DirectX::SimpleMath::Vector2(sidebarX + 10.0f, 90.0f), DirectX::Colors::Yellow);

    float fy = 110.0f;
    for (int i = 0; i < static_cast<int>(m_grid3D.size()); ++i)
    {
        std::wstring label = L"Floor " + std::to_wstring(i + 1);
        DrawButton(fy, label.c_str(), (m_currentFloorIdx == i), 10.0f);
        fy += 30.0f;
    }

    // タイル・敵ツール選択ボタン一覧
    if (m_font)
        m_font->DrawString(m_spriteBatch.get(), L"--- Tools ---",
                           DirectX::SimpleMath::Vector2(sidebarX + 10.0f, fy + 5.0f), DirectX::Colors::Yellow);

    float ty = fy + 25.0f;
    struct Tool
    {
        int id;
        const wchar_t* name;
    };
    const std::vector<Tool> tools = {{TILE_WALL, L"Wall"},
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
        DrawButton(ty, t.name, (m_selectedTileId == t.id), 35.0f);
        m_spriteBatch->Draw(m_blankTexture.Get(), DirectX::SimpleMath::Vector2(sidebarX + 15.0f, ty + 5.0f), nullptr,
                            GetTileColor(t.id), 0.0f, DirectX::SimpleMath::Vector2::Zero,
                            DirectX::SimpleMath::Vector2(20.0f, 15.0f));
        ty += 30.0f;
    }

    // マップサイズ調整ボタン
    if (m_font)
        m_font->DrawString(m_spriteBatch.get(), L"--- Map Size ([T] Trim) ---",
                           DirectX::SimpleMath::Vector2(sidebarX + 10.0f, ty + 5.0f), DirectX::Colors::Yellow);

    float sy = ty + 25.0f;
    std::wstring wText = L"[+] Width: " + std::to_wstring(m_mapWidth) + L"  [-]";
    DrawButton(sy, wText.c_str(), false, 10.0f);
    std::wstring hText = L"[+] Height: " + std::to_wstring(m_mapHeight) + L" [-]";
    DrawButton(sy + 30.0f, hText.c_str(), false, 10.0f);

    // 敵切替・追加・削除ボタン
    if (m_font)
        m_font->DrawString(m_spriteBatch.get(), L"--- Enemies ---",
                           DirectX::SimpleMath::Vector2(sidebarX + 10.0f, sy + 60.0f), DirectX::Colors::Yellow);

    float ey = sy + 80.0f;
    std::wstring eText = L"[<] Enemy " + std::to_wstring(m_currentEnemyIdx + 1) + L" [>]";
    DrawButton(ey, eText.c_str(), false, 10.0f);
    DrawButton(ey + 30.0f, L"[+] Add New Enemy", false, 10.0f);
    DrawButton(ey + 60.0f, L"[-] Delete Enemy", false, 10.0f);

    // 画面左下のデバッグ通知
    if (m_debugTimer > 0.0f && m_font)
    {
        float alpha = std::min(m_debugTimer, 1.0f);
        m_font->DrawString(m_spriteBatch.get(), m_debugMessage.c_str(),
                           DirectX::SimpleMath::Vector2(20.0f, screenH - 40.0f),
                           DirectX::SimpleMath::Color(0.2f, 1.0f, 0.2f, alpha));
    }

    m_spriteBatch->End();
}