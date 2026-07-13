#pragma once
#include "GameContext.h"
#include "../Torch.h"
#include "../Stage.h"
#include "../Inventory.h"
#include "../LootObject/Item.h"
#include "../Effect/EffectManager.h"
#include "Camera.h"
#include <memory>
#include <DirectXMath.h>
#include <DirectXCollision.h>

class Player
{
private:
    // ==========================================
    // 定数パラメーター（調整用）
    // ==========================================
    static constexpr float GRAVITY = 15.0f;
    static constexpr float JUMP_SPEED = 6.0f;
    static constexpr float INTERACT_DISTANCE = 3.0f;
    static constexpr float JUMP_SCARE_DURATION = 1.5f;

    static constexpr float WALK_SPEED = 5.0f;
    static constexpr float DASH_SPEED = 8.5f;
    static constexpr float MAX_STAMINA = 100.0f;
    static constexpr float STAMINA_DECREASE_RATE = 40.0f;
    static constexpr float STAMINA_RECOVER_RATE = 20.0f;
    static constexpr float STAMINA_RECOVERY_THRESHOLD = 30.0f;

public:
    Player();

    ~Player();

    // ★ 修正：引数に startYaw を追加し、GameManagerからの呼び出しに対応
    void Initialize(GameContext& gameContext, DirectX::XMFLOAT3 startPos, float startYaw = 0.0f);

    void Update(GameContext& gameContext, const Stage* stage);

    void Render(GameContext& gameContext, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    Inventory& GetInventory()
    {
        return m_inventory;
    }

    bool IsInventoryOpen() const
    {
        return m_isInventoryOpen;
    }

    DirectX::XMFLOAT3 GetPosition() const
    {
        return m_position;
    }

    Torch* GetTorch() const
    {
        return m_torch.get();
    }

    Camera* GetCamera() const
    {
        return m_camera.get();
    }

    bool GetIsDead() const
    {
        return m_isDead;
    }

    bool GetIsDying() const
    {
        return m_isDying;
    }

    void CatchByEnemy(DirectX::XMFLOAT3 enemyFacePos);

    bool CanInteract() const
    {
        return m_canInteract;
    }

    DirectX::XMFLOAT3 GetInteractTargetPos() const
    {
        return m_interactTargetPos;
    }

    float GetStaminaRatio() const
    {
        return m_stamina / MAX_STAMINA;
    }

    bool GetIsExhausted() const
    {
        return m_isExhausted;
    }

    const Inventory& GetInventory() const
    {
        return m_inventory;
    }

private:
    // ==========================================
    // 内部変数（ステータス・コンポーネント）
    // ==========================================
    DirectX::XMFLOAT3 m_position;
    DirectX::XMFLOAT3 m_velocity;
    float m_radius;
    float m_height;

    std::unique_ptr<Camera> m_camera;
    std::unique_ptr<Torch> m_torch;
    Inventory m_inventory;
    bool m_isInventoryOpen = false;
    bool m_prevTabState = false;

    std::unique_ptr<EffectManager> m_effectManager;

    bool m_canInteract = false;
    DirectX::XMFLOAT3 m_interactTargetPos;

    bool m_isDying = false;
    bool m_isDead = false;
    float m_deathTimer = 0.0f;
    DirectX::XMFLOAT3 m_enemyFacePos = {0, 0, 0};

    float m_stamina;
    bool m_isDashing;
    bool m_isExhausted;
};