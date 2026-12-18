#pragma once
#include "GameContext.h"
#include <string>
#include <vector>
#include <memory>
#include <DirectXMath.h>
#include <SimpleMath.h>
#include <SpriteBatch.h>
#include <SpriteFont.h>
#include <CommonStates.h>
#include <wrl/client.h>

class StageEditor
{
private:
    // ==========================================
    // 定数パラメーター（調整用）
    // ==========================================
    static constexpr int DEFAULT_MAP_WIDTH = 30;
    static constexpr int DEFAULT_MAP_HEIGHT = 30;

    static constexpr float TILE_WORLD_SIZE = 4.0f;
    static constexpr float FLOOR_BASE_Y = -2.0f;

    static constexpr float SIDEBAR_WIDTH = 260.0f;
    static constexpr float BUTTON_HEIGHT = 25.0f;
    static constexpr float BUTTON_PADDING_X = 10.0f;

    static constexpr int TILE_NONE = 0;
    static constexpr int TILE_WALL = 1;
    static constexpr int TILE_EXIT = 2;
    static constexpr int TILE_STAIRS_N = 3;
    static constexpr int TILE_STAIRS_E = 4;
    static constexpr int TILE_STAIRS_S = 5;
    static constexpr int TILE_STAIRS_W = 6;

    static constexpr int TOOL_ENEMY_START = 8;
    static constexpr int TOOL_ENEMY_ROUTE = 9;

    // 編集用としてエディタ内で一時的に保持する敵のデータ構造
    struct EditorEnemyData
    {
        DirectX::SimpleMath::Vector3 startPos;
        bool hasStart = false;
        std::vector<DirectX::SimpleMath::Vector3> checkpoints;
    };

public:
    // ==========================================
    // 公開関数
    // ==========================================
    StageEditor();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);

    void Update(GameContext& context);

    void Render(GameContext& context);

    void LoadMapData(const std::string& jsonPath, int mapIndex);

    void SaveMapData(const std::string& jsonPath, int mapIndex);

private:
    // ==========================================
    // 内部関数
    // ==========================================
    void LoadCSV(int floorIdx, const std::string& path);
    void SaveCSV(int floorIdx, const std::string& path);
    void AddNewFloor();
    void DeleteCurrentFloor();
    void ResizeMap();
    void TrimMap();

    void SetDebugMessage(const std::wstring& message, float duration = 3.0f);
    void CreateBlankTexture(ID3D11Device* device);
    DirectX::SimpleMath::Color GetTileColor(int tileId) const;

    // ==========================================
    // エディタの内部データ
    // ==========================================
    std::vector<std::vector<std::vector<int>>> m_grid3D;
    std::vector<std::string> m_csvPaths;

    std::string m_jsonPath = "Resources/Map/MapConfig.json";
    int m_mapIndex = 0;

    int m_currentFloorIdx = 0;
    int m_selectedTileId = TILE_WALL;

    int m_mapWidth = 0;
    int m_mapHeight = 0;

    std::vector<EditorEnemyData> m_editorEnemies;
    int m_currentEnemyIdx = 0;

    // ==========================================
    // 描画・UI用リソースとカメラ制御
    // ==========================================
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<DirectX::CommonStates> m_states;
    std::unique_ptr<DirectX::SpriteFont> m_font;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture;

    DirectX::SimpleMath::Vector2 m_cameraPos;
    float m_zoom = 32.0f;

    int m_prevScrollWheelValue = 0;
    bool m_prevMiddleButton = false;
    bool m_prevLeftButton = false;
    bool m_prevRightButton = false;
    DirectX::SimpleMath::Vector2 m_dragStartMousePos;
    DirectX::SimpleMath::Vector2 m_dragStartCameraPos;

    bool m_prevQ = false;
    bool m_prevE = false;
    bool m_prevS = false;
    bool m_prevN = false;
    bool m_prevT = false;

    // ==========================================
    // デバッグメッセージ表示用
    // ==========================================
    std::wstring m_debugMessage;
    float m_debugTimer = 0.0f;
};