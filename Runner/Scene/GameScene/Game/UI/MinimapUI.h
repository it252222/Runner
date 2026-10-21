#pragma once
#include "pch.h"
#include "GameContext.h"
#include "../Stage/Stage.h"
#include <SpriteBatch.h>
#include <CommonStates.h>
#include <SimpleMath.h>
#include <wrl/client.h>
#include <vector>

class MinimapUI
{
public:
    MinimapUI();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context, Stage* stage);
    void Update(const DirectX::SimpleMath::Vector3& playerPos,
                const std::vector<DirectX::SimpleMath::Vector3>& enemyPositions);
    void Render(GameContext& gameContext);

private:
    void CreateIconTexture(ID3D11Device* device);
    DirectX::SimpleMath::Vector2 WorldToMinimapPos(const DirectX::SimpleMath::Vector3& worldPos,
                                                   float currentScale) const;

private:
    // メンバー変数

    // 描画ユーティリティ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch; // 2D描画用
    std::unique_ptr<DirectX::CommonStates> m_states;     // ブレンドやサンプラーの状態管理用

    // マップのタイルやアイコンを描画するための基準テクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_iconTexture;

    // ステージの全体サイズ
    int m_mapWidth = 0;
    int m_mapHeight = 0;

    // キャラクターの現在位置データ
    DirectX::SimpleMath::Vector3 m_playerPos;
    std::vector<DirectX::SimpleMath::Vector3> m_enemyPositions;

    // 探索済みマップを管理する3次元配列
    std::vector<std::vector<std::vector<bool>>> m_explored;

    // マップの構造データへの参照と、プレイヤーが現在いる階層
    const Stage* m_currentStage = nullptr;
    int m_currentFloorIdx = 0;
};