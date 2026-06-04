#pragma once
#include "pch.h"
#include "GameContext.h"
#include "Player.h"
#include "Stage.h"
#include <GeometricPrimitive.h>
#include <Effects.h>
#include <vector>
#include <queue>         // ★追加
#include <unordered_map> // ★追加

enum class EnemyState
{
    Patrol,
    LookAround,
    Chase
};

class Enemy
{
public:
    Enemy();
    void Initialize(GameContext& context, DirectX::XMFLOAT3 startPos);
    void Update(GameContext& context, const Stage* stage, const Player* player);
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);
    void SetCheckpoints(const std::vector<DirectX::XMFLOAT3>& points);
    DirectX::XMFLOAT3 GetPosition() const
    {
        return m_position;
    }

private:
    EnemyState m_state;
    DirectX::XMFLOAT3 m_position;
    float m_velocityY;
    float m_yaw;
    float m_patrolSpeed;
    float m_chaseSpeed;
    float m_radius;

    std::vector<DirectX::XMFLOAT3> m_checkpoints;
    int m_currentCheckpointIndex;

    float m_lookTimer;
    float m_baseYaw;

    DirectX::XMFLOAT3 m_lastKnownPlayerPos;
    float m_loseTimer;

    float m_sightRange;
    float m_sightAngle;

    // =========================================================
    // ★追加：A*探索関連
    // =========================================================
    std::vector<DirectX::XMFLOAT3> m_currentPath; // 計算された歩くべきルート
    std::vector<DirectX::XMFLOAT3> CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage);

    bool CanSeePlayer(const Player* player, const Stage* stage) const;
    void FindNearestCheckpoint(const Stage* stage);
    void MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage);

    std::unique_ptr<DirectX::GeometricPrimitive> m_shape;
    std::unique_ptr<DirectX::BasicEffect> m_effect;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
};