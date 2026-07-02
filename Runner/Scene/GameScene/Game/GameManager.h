#pragma once
#include <memory>
#include <vector>
#include <string>
#include <DirectXMath.h>
#include "GameContext.h"
#include "Stage.h"
#include "Torch.h"
#include "Floor.h"
#include "Player/Player.h"
#include "Enemy/Enemy.h"
#include "UI/UIManager.h"
#include "MapData.h"

class GameManager
{
public:
    GameManager();

    void Initialize(GameContext& gameContext);

    void Update(GameContext& gameContext);

    void Render(GameContext& gameContext);

    bool GetIsPlayerDead() const;

    bool GetIsPlayerEscaped() const;

private:
    void LoadMapConfig(const std::string& jsonPath);

private:
    // ==========================================
    // 内部変数（ステータス・コンポーネント）
    // ==========================================
    std::unique_ptr<Stage> m_stage;
    std::unique_ptr<Torch> m_torch;
    std::unique_ptr<Floor> m_floor;
    std::unique_ptr<Floor> m_ceiling;
    std::unique_ptr<Player> m_player;

    // 複数の敵を同時に管理するためのリスト
    std::vector<std::unique_ptr<Enemy>> m_enemies;

    std::unique_ptr<UIManager> m_uiManager;

    std::vector<MapData> m_mapDataList;
    int m_currentMapIndex;

    bool m_isPlayerEscaped;
};