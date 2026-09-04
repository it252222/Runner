#pragma once
#include "GameContext.h"
#include "../Player/Player.h"
#include "../Stage/Stage.h"
#include "InteractUI.h"
#include "MinimapUI.h"
#include "StaminaUI.h"
#include <memory>
#include <vector>
#include <DirectXMath.h>
#include <SimpleMath.h>

#include <wrl/client.h>
#include <SpriteBatch.h>
#include <CommonStates.h>

class UIManager
{
public:
    UIManager();

    void Initialize(GameContext& context, Stage* stage);

    void Update(GameContext& context, const Player* player,
                const std::vector<DirectX::SimpleMath::Vector3>& enemyPositions);

    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

private:
    std::unique_ptr<InteractUI> m_interactUI;
    std::unique_ptr<MinimapUI> m_minimapUI;
    std::unique_ptr<StaminaUI> m_staminaUI;

    bool m_canInteract = false;
    DirectX::XMFLOAT3 m_interactTargetPos;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_operationUITexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<DirectX::CommonStates> m_states;
};