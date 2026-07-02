#pragma once
#include "GameContext.h"
#include "../Player/Player.h"
#include "../Stage.h"
#include "EnemyAnimator.h"
#include <vector>
#include <queue>
#include <unordered_map>

enum class EnemyState
{
    Patrol,
    LookAround,
    Chase
};

class Enemy
{
private:
    // ==========================================
    // 定数パラメーター（調整用）
    // ==========================================
    static constexpr float SIGHT_RANGE = 7.0f;        // 視界の距離
    static constexpr float SIGHT_ANGLE = 90.0f;       // 視界の角度
    static constexpr float FACE_HEIGHT_OFFSET = 1.6f; // 敵の顔の高さ
    static constexpr float GRAVITY = 15.0f;           // 重力
    static constexpr float REACH_DISTANCE = 0.5f;     // 目的地に到達したとみなす距離
    static constexpr float LOOK_AROUND_TIME = 3.0f;   // 周りを見回す時間（秒）
    static constexpr float LOSE_TARGET_TIME = 3.0f;   // プレイヤーを見失ってから諦めるまでの時間（秒）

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

    DirectX::XMFLOAT3 GetFacePosition() const
    {
        return DirectX::XMFLOAT3(m_position.x, m_position.y + FACE_HEIGHT_OFFSET, m_position.z);
    }

private:
    // ==========================================
    // 内部変数（ステータス・コンポーネント）
    // ==========================================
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

    std::vector<DirectX::XMFLOAT3> m_currentPath;
    std::vector<DirectX::XMFLOAT3> CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage);

    bool CanSeePlayer(const Player* player, const Stage* stage) const;
    void FindNearestCheckpoint(const Stage* stage);
    void MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage);

    EnemyAnimator m_animator;

    // 松明の情報
    DirectX::XMFLOAT3 m_torchPos = {0, 0, 0};
    DirectX::XMFLOAT3 m_torchColor = {1, 1, 1};
    float m_torchRange = 0.0f;
};