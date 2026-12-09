#pragma once
#include <memory>
#include <DirectXMath.h>
#include <DirectXCollision.h>
#include "GameContext.h"
#include "Camera.h"
#include "PlayerAnimator.h"
#include "../Stage/Stage.h"
#include "../Inventory.h"
#include "../LootObject/Item.h"
#include "../Effect/EffectManager.h"
#include "../GameEngine/Engine/Component/ComponentOwner.h"
#include "../GameEngine/Engine/Component/GameObject.h"

class Player : public GameObject
{
private:
    // 物理・移動に関する定数
    static constexpr float GRAVITY = 15.0f;            // プレイヤーに働く重力の強さ
    static constexpr float JUMP_SPEED = 6.0f;          // ジャンプ時の初速度
    static constexpr float INTERACT_DISTANCE = 3.0f;   // アイテムやドアを操作できる最大距離
    static constexpr float JUMP_SCARE_DURATION = 1.5f; // ジャンプスケア演出の継続時間

    static constexpr float WALK_SPEED = 4.0f;                  // 通常歩行時の移動速度
    static constexpr float DASH_SPEED = 7.0f;                  // ダッシュ時の移動速度
    static constexpr float MAX_STAMINA = 100.0f;               // スタミナの最大値
    static constexpr float STAMINA_DECREASE_RATE = 40.0f;      // ダッシュ中に減るスタミナの速度
    static constexpr float STAMINA_RECOVER_RATE = 20.0f;       // 非ダッシュ時に回復するスタミナの速度
    static constexpr float STAMINA_RECOVERY_THRESHOLD = 30.0f; // 息切れ状態から回復可能になる閾値

    static constexpr float WALK_INTERVAL = 0.45f; // 歩行時の足音再生間隔
    static constexpr float RUN_INTERVAL = 0.28f;  // 走行時の足音再生間隔

public:
    Player();
    ~Player();

    void Initialize(GameContext& gameContext, DirectX::XMFLOAT3 startPos, float startYaw = 0.0f);
    void Update(GameContext& gameContext, const Stage* stage);
    void Render(GameContext& gameContext, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, bool showHitboxes = false);

    // インベントリ関連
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

    // 位置・カメラ・ステータス取得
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

    EffectManager* GetEffectManager() const
    {
        return m_effectManager.get();
    }

private:
    // 物理・ステータス変数
    DirectX::XMFLOAT3 m_velocity; // プレイヤーの移動速度ベクトル
    float m_height;               // プレイヤーの目の高さ
    float m_radius;               // 当たり判定用球体の半径

    // サブシステム
    std::unique_ptr<Camera> m_camera;                           // 視点カメラ
    Inventory m_inventory;                                      // 所持品インベントリ
    bool m_isInventoryOpen = false;                             // インベントリ画面が開いているかどうか
    std::unique_ptr<EffectManager> m_effectManager;             // 画面エフェクトマネージャー
    PlayerAnimator m_animator;                                  // 3人称視点時のプレイヤーアニメーター
    std::unique_ptr<DirectX::GeometricPrimitive> m_debugSphere; // デバッグ用コリジョン表示モデル

    // インタラクト
    bool m_canInteract = false;            // 現在オブジェクトを操作できるかどうか
    DirectX::XMFLOAT3 m_interactTargetPos; // 操作対象オブジェクトの中心座標

    // 死亡・演出関
    bool m_isDying = false;           // 敵に捕まって死亡演出中かどうか
    bool m_isDead = false;            // 完全にお亡くなりになったかどうか
    float m_deathTimer = 0.0f;        // 死亡演出の経過時間
    DirectX::XMFLOAT3 m_enemyFacePos; // 敵の顔の位置

    // スタミナ・移動状態
    float m_stamina;                  // 現在のスタミナ残量
    bool m_isDashing;                 // ダッシュ中かどうか
    float m_footstepTimer = 0.0f;     // 足音再生用のタイマー
    bool m_wasFootstepActive = false; // 前フレームで足音再生状態だったかどうか
    bool m_isExhausted;               // スタミナ切れ状態かどうか

    // 入力追跡用
    int m_prevMouseX = 0;
    int m_prevMouseY = 0;
    bool m_hasPrevMouse = false;
};