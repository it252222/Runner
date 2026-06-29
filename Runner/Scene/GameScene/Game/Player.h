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
public:
    Player();
    void Initialize(GameContext& gameContext, DirectX::XMFLOAT3 startPos);
    void Update(GameContext& gameContext, const Stage* stage);

    // 3D描画用の view と proj を受け取る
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
        return false;
    }

private:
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
};