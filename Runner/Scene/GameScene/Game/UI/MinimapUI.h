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
public:
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context, Stage* stage);

    // UIマネージャー統合を見据えた分離
    void Update(const DirectX::SimpleMath::Vector3& playerPos,
                const std::vector<DirectX::SimpleMath::Vector3>& enemyPositions);
    void Render(GameContext& gameContext);

private:
    void CreateMapTexture(ID3D11Device* device, Stage* stage);
    void CreateIconTexture(ID3D11Device* device);
    DirectX::SimpleMath::Vector2 WorldToMinimapPos(const DirectX::SimpleMath::Vector3& worldPos) const;

    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<DirectX::CommonStates> m_states;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_mapTexture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_iconTexture;

    int m_mapWidth = 0;
    int m_mapHeight = 0;
    const float MAP_SCALE = 15.0f; // ズーム倍率

    // Updateで受け取った座標データを保持しておく変数
    DirectX::SimpleMath::Vector3 m_playerPos;
    std::vector<DirectX::SimpleMath::Vector3> m_enemyPositions;
};