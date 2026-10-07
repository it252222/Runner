#pragma once
#include <memory>
#include <vector>
#include <string>
#include <DirectXMath.h>
#include "GameContext.h"
#include "Stage/Stage.h"
#include "Torch.h"
#include "Stage/Floor.h"
#include "Player/Player.h"
#include "Enemy/Enemy.h"
#include "UI/UIManager.h"
#include "MapData.h"
#include "Stage/ReflectionMap.h"
#include "../GameEngine/Engine/System/PrefabManager.h"
#include "TextRenderer.h"
#include <SpriteBatch.h>
#include "../../../SettingsUI.h"
#include "../GameEngine/EditorSelection.h"

class GameManager
{
public:
    static GameManager* GetInstance()
    {
        return s_instance;
    }

    GameManager();
    ~GameManager();

    void Initialize(GameContext& gameContext);
    void Update(GameContext& gameContext);
    void Render(GameContext& gameContext);

    void SetPaused(bool paused)
    {
        m_isPaused = paused;
    }

    void SetOverrideCamera(DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, DirectX::XMFLOAT3 pos)
    {
        m_overrideView = view;
        m_overrideProj = proj;
        m_overridePos = pos;
        m_hasOverrideCamera = true;
    }

    void ClearOverrideCamera()
    {
        m_hasOverrideCamera = false;
    }

    bool Raycast(const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& dir, float& outDist, std::string& outName,
                 DirectX::XMFLOAT3& outPos);

    void CreateEmptyObject();
    void SpawnPrefabInScene(const std::string& prefabName);

    bool GetIsPlayerDead() const;
    bool GetIsPlayerEscaped() const;

    bool GetReturnToTitle() const
    {
        return m_returnToTitle;
    }

    std::vector<SelectedObjectInfo> GetHierarchyObjects();

    static std::vector<std::shared_ptr<Item>> s_carriedItems;
    void PrepareResultData();

private:
    void LoadMapConfig(const std::string& jsonPath);

private:
    static constexpr float ITEM_DROP_Y_OFFSET = 0.5f;
    static constexpr float ITEM_DROP_SCATTER = 1.0f;

    static constexpr float POPUP_TEXT_OFFSET_Y = 45.0f;
    static constexpr float POPUP_TEXT_HALF_WIDTH = 150.0f;
    static constexpr float POPUP_TEXT_HALF_HEIGHT = 30.0f;
    static constexpr float POPUP_TEXT_SCALE = 1.4f;

    std::unique_ptr<Stage> m_stage;
    std::unique_ptr<Torch> m_torch;
    std::unique_ptr<Floor> m_floor;
    std::unique_ptr<Floor> m_ceiling;
    std::unique_ptr<Player> m_player;
    std::unique_ptr<ReflectionMap> m_reflectionMap;

    std::vector<std::unique_ptr<Enemy>> m_enemies;
    std::unique_ptr<UIManager> m_uiManager;
    std::vector<MapData> m_mapDataList;
    int m_currentMapIndex;
    bool m_isPlayerEscaped;

    bool m_showHitboxes = false;
    bool m_prevF3 = false;
    bool m_prevF = false;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<TextRenderer> m_textRenderer;
    bool m_canInteractElevator = false;

    std::unique_ptr<SettingsUI> m_settingsUI;
    bool m_isSettingsOpen = false;
    bool m_prevEsc = false;
    bool m_returnToTitle = false;

    static GameManager* s_instance;
    bool m_isPaused = false;
    bool m_hasOverrideCamera = false;
    DirectX::XMMATRIX m_overrideView = DirectX::XMMatrixIdentity();
    DirectX::XMMATRIX m_overrideProj = DirectX::XMMatrixIdentity();
    DirectX::XMFLOAT3 m_overridePos = {0, 0, 0};

    GameContext* m_currentGameContext = nullptr; 

    void SaveCurrentPlayerStart();
    void SaveEnemyStart(size_t index);
    void SaveMapConfig();
};