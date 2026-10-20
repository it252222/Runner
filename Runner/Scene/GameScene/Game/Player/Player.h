#pragma once
#include "GameContext.h"
#include "../Stage/Stage.h"
#include "../Inventory.h"
#include "../LootObject/Item.h"
#include "../Effect/EffectManager.h"
#include "Camera.h"
#include "PlayerAnimator.h"
#include "../GameEngine/Engine/Component/ComponentOwner.h"
#include <memory>
#include <DirectXMath.h>
#include <DirectXCollision.h>

#include "../GameEngine/Engine/Component/GameObject.h"

/**
 * @brief プレイヤーキャラクターを管理するクラス
 */
class Player : public GameObject
{
private:
    // 定数パラメーター
    static constexpr float GRAVITY = 15.0f;            // 重力
    static constexpr float JUMP_SPEED = 6.0f;          // ジャンプ力
    static constexpr float INTERACT_DISTANCE = 3.0f;   // アイテムを拾える距離
    static constexpr float JUMP_SCARE_DURATION = 1.5f; // カメラの揺れの大きさ

    static constexpr float WALK_SPEED = 4.0f;                  // 歩く速度
    static constexpr float DASH_SPEED = 7.0f;                  // 走る速度
    static constexpr float MAX_STAMINA = 100.0f;               // スタミナ最大値
    static constexpr float STAMINA_DECREASE_RATE = 40.0f;      // スタミナの減る速度
    static constexpr float STAMINA_RECOVER_RATE = 20.0f;       // スタミナの回復速度
    static constexpr float STAMINA_RECOVERY_THRESHOLD = 30.0f; // スタミナがなくなった時の制限

    static constexpr float WALK_INTERVAL = 0.45f; // 歩く足音の間隔(秒)
    static constexpr float RUN_INTERVAL = 0.28f;  // 走る足音の間隔(秒)

public:
    Player();
    ~Player();

    /** @brief プレイヤーの初期化 */
    void Initialize(GameContext& gameContext, DirectX::XMFLOAT3 startPos, float startYaw = 0.0f);

    /** @brief プレイヤーの更新 */
    void Update(GameContext& gameContext, const Stage* stage);

    /** @brief プレイヤーの描画 */
    void Render(GameContext& gameContext, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, bool showHitboxes = false);

    Inventory& GetInventory()
    {
        return m_inventory;
    }
    const Inventory& GetInventory() const
    {
        return m_inventory;
    }

    bool IsInventoryOpen() const
    {
        return m_isInventoryOpen;
    }

    // プレイヤーの現在位置を取得（GameObjectのGetPositionを利用）
    DirectX::XMFLOAT3 GetPosition() const
    {
        auto pos = GameObject::GetPosition();
        return DirectX::XMFLOAT3(pos.x, pos.y, pos.z);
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

    /** @brief 敵に捕まった際の死亡演出を開始する */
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

    // 敵がダッシュ音を検知するための状態取得
    bool GetIsDashing() const
    {
        return m_isDashing;
    }

    void SetPosition(const DirectX::SimpleMath::Vector3& pos) override
    {
        GameObject::SetPosition(pos);
    }

    void SetPosition(const DirectX::XMFLOAT3& pos)
    {
        GameObject::SetPosition(DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z));
    }

    // エフェクトへのアクセサ
    EffectManager* GetEffectManager() const
    {
        return m_effectManager.get();
    }

private:
    DirectX::XMFLOAT3 m_velocity;
    float m_height;
    float m_radius;

    std::unique_ptr<Camera> m_camera;
    Inventory m_inventory;
    bool m_isInventoryOpen = false;
    bool m_prevTabState = false;

    bool m_prevF5 = false;
    bool m_prevF = false;

    std::unique_ptr<EffectManager> m_effectManager;

    bool m_canInteract = false;
    DirectX::XMFLOAT3 m_interactTargetPos;

    bool m_isDying = false;
    bool m_isDead = false;
    float m_deathTimer = 0.0f;
    DirectX::XMFLOAT3 m_enemyFacePos = {0, 0, 0};

    float m_stamina;
    bool m_isDashing;
    float m_footstepTimer = 0.0f;
    bool m_isExhausted;

    std::unique_ptr<DirectX::GeometricPrimitive> m_debugSphere;
    PlayerAnimator m_animator;
};