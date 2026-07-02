#pragma once
#include "pch.h"
#include "GameContext.h"
#include "../Stage.h"
#include <SpriteBatch.h>
#include <CommonStates.h>
#include <SimpleMath.h>
#include <wrl/client.h>
#include <vector>

class MinimapUI
{
private:
    // ==========================================
    // 定数パラメーター（調整用）
    // ==========================================
    static constexpr float MAP_SCALE = 15.0f; // ミニマップの描画スケール
    static constexpr int VISION_RADIUS = 1;   // 視界の広さ（周囲何マスを開放するか）

public:
    MinimapUI();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context, Stage* stage);

    void Update(const DirectX::SimpleMath::Vector3& playerPos,
                const std::vector<DirectX::SimpleMath::Vector3>& enemyPositions);

    void Render(GameContext& gameContext);

private:
    void CreateIconTexture(ID3D11Device* device);

    DirectX::SimpleMath::Vector2 WorldToMinimapPos(const DirectX::SimpleMath::Vector3& worldPos) const;

private:
    // ==========================================
    // 内部変数（ステータス・コンポーネント）
    // ==========================================
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<DirectX::CommonStates> m_states;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_iconTexture;

    int m_mapWidth = 0;
    int m_mapHeight = 0;

    DirectX::SimpleMath::Vector3 m_playerPos;
    std::vector<DirectX::SimpleMath::Vector3> m_enemyPositions;

    std::vector<std::vector<std::vector<bool>>> m_explored;

    const Stage* m_currentStage = nullptr;
    int m_currentFloorIdx = 0;
};