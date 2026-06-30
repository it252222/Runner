#pragma once
#include "GameContext.h"
#include "Torch.h"
#include "Stage.h"
#include "Inventory.h"
#include "LootObject/Item.h"
#include "UI/InteractUI.h"
#include "Effect/EffectManager.h"
#include <memory>
#include <DirectXMath.h>
#include <DirectXCollision.h>

class Player
{
private:
    // 定数宣言
    static constexpr float GRAVITY = 15.0f;                // 重力の強さ
    static constexpr float JUMP_SPEED = 6.0f;              // ジャンプの初速
    static constexpr float INTERACT_DISTANCE = 3.0f;       // アイテムを拾える最大距離
    static constexpr float JUMP_SCARE_DURATION = 1.5f;     // ジャンプスケアの演出時間（秒）
    static constexpr float JUMP_SCARE_SHAKE_MAX = 0.15f;   // ジャンプスケア時のカメラの最大ブレ幅
    static constexpr float JUMP_SCARE_PITCH_OFFSET = 1.0f; // ジャンプスケア時に敵の顔を見上げる高さ補正

public:
    // コンストラクタ
    Player();
    // 初期化関数
    void Initialize(GameContext& gameContext, DirectX::XMFLOAT3 startPos);
    // 更新関数
    void Update(GameContext& gameContext, const Stage* stage);
    // 描画関数
    void Render(GameContext& gameContext, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    Inventory& GetInventory()
    {
        return m_inventory;
    }
    bool IsInventoryOpen() const
    {
        return m_isInventoryOpen;
    }

    // 情報取得ゲッター
    DirectX::XMFLOAT3 GetPosition() const
    {
        return m_position;
    }
    DirectX::XMFLOAT3 GetCameraPosition() const;
    DirectX::XMFLOAT3 GetCameraTarget() const;
    DirectX::XMFLOAT3 GetForwardVector() const;
    Torch* GetTorch() const
    {
        return m_torch.get();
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

private:
    // 内部変数
    DirectX::XMFLOAT3 m_position; // プレイヤーの足元の座標
    DirectX::XMFLOAT3 m_velocity; // 速度（落下・ジャンプ用）
    float m_radius;               // 体の太さ（当たり判定の半径）
    float m_height;               // 身長（目の高さ）
    float m_moveSpeed;            // 歩く速さ
    float m_yaw;                  // 左右の角度（Y軸回転）
    float m_pitch;                // 上下の角度（X軸回転）

    std::unique_ptr<Torch> m_torch; // プレイヤーが携える松明
    Inventory m_inventory;
    bool m_isInventoryOpen = false;
    bool m_prevTabState = false;

    // UIとエフェクトの管理用
    std::unique_ptr<InteractUI> m_interactUI;
    std::unique_ptr<EffectManager> m_effectManager;
    bool m_canInteract = false;
    DirectX::XMFLOAT3 m_interactTargetPos;

    // ジャンプスケア（死亡演出）用変数
    bool m_isDying = false;
    bool m_isDead = false;
    float m_deathTimer = 0.0f;
    DirectX::XMFLOAT3 m_enemyFacePos = {0, 0, 0};
};