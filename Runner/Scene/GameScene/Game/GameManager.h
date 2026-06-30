#pragma once
#include <memory>
#include <vector>
#include <DirectXMath.h>
#include "GameContext.h"
#include "Stage.h"
#include "Torch.h"
#include "Floor.h"
#include "Player.h"
#include "Enemy/Enemy.h"
#include "UI/MinimapUI.h"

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
    // 内部変数
    std::unique_ptr<Stage> m_stage;
    std::unique_ptr<Torch> m_torch;
    std::unique_ptr<Floor> m_floor;
    std::unique_ptr<Floor> m_ceiling;
    std::unique_ptr<Player> m_player;
    std::unique_ptr<Enemy> m_enemy;
    std::unique_ptr<MinimapUI> m_miniMap;

    DirectX::XMFLOAT3 m_cameraPos;

    bool m_isPlayerEscaped;
};