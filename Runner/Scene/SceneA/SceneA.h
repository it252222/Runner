// SceneA.h の変更点
#pragma once
#include "../../ImaseLib/SceneManager.h"
#include "GameContext.h"
#include "../SceneId.h"
#include "Game/Stage.h" // Wall.h の代わりに Stage.h にする
#include "Game/Torch.h"
#include "Game/Floor.h"
#include "Game/Player.h"
#include "Game/Enemy.h"
#include "Game/Models/Shelf.h"

class SceneA : public Imase::SceneBase<SceneId, GameContext>
{
public:
    void Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext) override;
    void Render(GameContext& gameContext) override;
    void OnEnter(GameContext& gameContext) override;

private:
    std::unique_ptr<Stage> m_stage;
    std::unique_ptr<Torch> m_torch;
    std::unique_ptr<Floor> m_floor;
    std::unique_ptr<Player> m_player;
    std::unique_ptr<Enemy> m_enemy;

    std::unique_ptr<Shelf> m_shelf;

    DirectX::XMFLOAT3 m_cameraPos;
};