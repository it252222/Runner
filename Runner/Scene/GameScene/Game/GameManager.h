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
#include "TextRenderer.h"
#include <SpriteBatch.h>
#include "../../../SettingsUI.h"

class GameManager
{
public:
    GameManager();

    void Initialize(GameContext& gameContext);
    void Update(GameContext& gameContext);
    void Render(GameContext& gameContext);

    bool GetIsPlayerDead() const;
    bool GetIsPlayerEscaped() const;

    bool GetReturnToTitle() const
    {
        return m_returnToTitle;
    }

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
};