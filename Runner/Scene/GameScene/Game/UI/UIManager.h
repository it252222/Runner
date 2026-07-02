// UIManager.h
#pragma once
#include "GameContext.h"
#include "../Player/Player.h"
#include "../Stage.h"
#include "InteractUI.h"
#include "MinimapUI.h"
#include "StaminaUI.h"
#include <memory>
#include <vector>
#include <DirectXMath.h>
#include <SimpleMath.h>

class UIManager
{
public:
    UIManager();

    void Initialize(GameContext& context, Stage* stage);

    void Update(GameContext& context, const Player* player,
                const std::vector<DirectX::SimpleMath::Vector3>& enemyPositions);

    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

private:
    // ==========================================
    // 内部変数（各UIコンポーネントの管理）
    // ==========================================
    std::unique_ptr<InteractUI> m_interactUI;
    std::unique_ptr<MinimapUI> m_minimapUI;
    std::unique_ptr<StaminaUI> m_staminaUI;

    bool m_canInteract = false;
    DirectX::XMFLOAT3 m_interactTargetPos;
};