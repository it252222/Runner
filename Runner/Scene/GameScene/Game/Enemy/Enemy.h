#pragma once
#include "GameContext.h"
#include "../Player/Player.h"
#include "../Stage/Stage.h"
#include "EnemyAnimator.h"
#include "../GameEngine/Engine/Component/ComponentOwner.h"
#include <vector>
#include <queue>
#include <unordered_map>
#include "../GameEngine/Engine/Component/GameObject.h"
#include "Scene/GameScene/Game/Component/LightComponent.h"

// 敵の行動状態
enum class EnemyState
{
    Patrol,     // 巡回
    LookAround, // 周囲を見渡す
    Chase       // プレイヤーを追跡
};

/**
 * @brief エネミーキャラクターを管理するクラス
 */
class Enemy : public GameObject
{
private:
    // 定数パラメーター（調整用）
    static constexpr float SIGHT_RANGE = 7.0f;        // 視界の距離
    static constexpr float SIGHT_ANGLE = 90.0f;       // 視界の角度
    static constexpr float FACE_HEIGHT_OFFSET = 1.6f; // 敵の顔の高さ（視点用）
    static constexpr float GRAVITY = 15.0f;           // 重力
    static constexpr float REACH_DISTANCE = 0.5f;     // 目的地に到達したとみなす距離
    static constexpr float LOOK_AROUND_TIME = 3.0f;   // 周りを見回す時間（秒）
    static constexpr float LOSE_TARGET_TIME = 4.0f;   // プレイヤーを見失ってから諦めるまでの時間（秒）

public:
    Enemy();

    /** @brief エネミーの初期化 */
    void Initialize(GameContext& context, DirectX::XMFLOAT3 startPos);

    /** @brief エネミーの更新 */
    void Update(GameContext& context, const Stage* stage, const Player* player);

    /** @brief エネミーの描画 */
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, bool showHitboxes = false);

    DirectX::XMFLOAT3 GetPosition() const
    {
        return m_position;
    }
    DirectX::XMFLOAT3 GetFacePosition() const
    {
        return DirectX::XMFLOAT3(m_position.x, m_position.y + FACE_HEIGHT_OFFSET, m_position.z);
    }

    void SetPosition(const DirectX::XMFLOAT3& pos)
    {
        m_position = pos;
    };

private:
    EnemyState m_state;           // 現在の状態
    DirectX::XMFLOAT3 m_position; // 現在座標
    float m_velocityY;            // 落下速度
    float m_yaw;                  // 向き（Y軸回転）
    float m_patrolSpeed;          // 巡回時の速度
    float m_chaseSpeed;           // 追跡時の速度
    float m_radius;               // 当たり判定の半径

    // ランダム巡回用のターゲット情報
    DirectX::XMFLOAT3 m_patrolTarget;
    bool m_hasPatrolTarget;
    bool m_isInvestigatingSound = false; // 音の調査中フラグ

    float m_lookTimer; // 見回し中の経過時間
    float m_baseYaw;   // 見回し開始時の基本の向き

    DirectX::XMFLOAT3 m_lastKnownPlayerPos; // 最後に確認したプレイヤーの座標
    float m_loseTimer;                      // プレイヤーを見失ってからの経過時間

    std::vector<DirectX::XMFLOAT3> m_currentPath; // 現在の移動経路

    // マップ内からランダムな目的地を決定する
    void ChooseRandomPatrolTarget(const Stage* stage, const Player* player);

    std::vector<DirectX::XMFLOAT3> CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage);
    bool CanSeePlayer(const Player* player, const Stage* stage) const;
    void MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage);

    EnemyAnimator m_animator;

    DirectX::XMFLOAT3 m_torchPos = {0, 0, 0};
    DirectX::XMFLOAT3 m_torchColor = {1, 1, 1};
    float m_torchRange = 0.0f;

    std::unique_ptr<DirectX::GeometricPrimitive> m_debugSphere;
    float m_repathTimer = 0.0f; // 経路計算のクールダウンタイマー
    float m_stuckTimer = 0.0f;  // スタック脱出用のクールダウンタイマー
};