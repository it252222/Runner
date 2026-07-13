#pragma once
#include "GameContext.h"
#include "../Player/Player.h"
#include "../Stage.h"
#include "EnemyAnimator.h"
#include <vector>
#include <queue>
#include <unordered_map>

// 敵の行動状態
enum class EnemyState
{
    Patrol,     // 巡回
    LookAround, // 周囲を見渡す
    Chase       // プレイヤーを追跡
};

// 敵キャラクターのAIおよび制御クラス
class Enemy
{
private:
    // ==========================================
    // 定数パラメーター（調整用）
    // ==========================================
    static constexpr float SIGHT_RANGE = 7.0f;        // 視界の距離
    static constexpr float SIGHT_ANGLE = 90.0f;       // 視界の角度
    static constexpr float FACE_HEIGHT_OFFSET = 1.6f; // 敵の顔の高さ（視点用）
    static constexpr float GRAVITY = 15.0f;           // 重力
    static constexpr float REACH_DISTANCE = 0.5f;     // 目的地に到達したとみなす距離
    static constexpr float LOOK_AROUND_TIME = 3.0f;   // 周りを見回す時間（秒）
    static constexpr float LOSE_TARGET_TIME = 3.0f;   // プレイヤーを見失ってから諦めるまでの時間（秒）

public:
    Enemy();

    // 初期化処理
    void Initialize(GameContext& context, DirectX::XMFLOAT3 startPos);

    // 更新処理（AI、移動）
    void Update(GameContext& context, const Stage* stage, const Player* player);

    // 描画処理
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    // 巡回ルートの設定
    void SetCheckpoints(const std::vector<DirectX::XMFLOAT3>& points);

    // 現在位置の取得
    DirectX::XMFLOAT3 GetPosition() const
    {
        return m_position;
    }

    // 視点（顔）の位置を取得
    DirectX::XMFLOAT3 GetFacePosition() const
    {
        return DirectX::XMFLOAT3(m_position.x, m_position.y + FACE_HEIGHT_OFFSET, m_position.z);
    }

private:
    // ==========================================
    // 内部変数（ステータス・コンポーネント）
    // ==========================================
    EnemyState m_state;           // 現在の状態
    DirectX::XMFLOAT3 m_position; // 現在座標
    float m_velocityY;            // 落下速度
    float m_yaw;                  // 向き（Y軸回転）
    float m_patrolSpeed;          // 巡回時の速度
    float m_chaseSpeed;           // 追跡時の速度
    float m_radius;               // 当たり判定の半径

    std::vector<DirectX::XMFLOAT3> m_checkpoints; // 巡回ポイント
    int m_currentCheckpointIndex;                 // 次に目指す巡回ポイントのインデックス

    float m_lookTimer; // 見回し中の経過時間
    float m_baseYaw;   // 見回し開始時の基本の向き

    DirectX::XMFLOAT3 m_lastKnownPlayerPos; // 最後に確認したプレイヤーの座標
    float m_loseTimer;                      // プレイヤーを見失ってからの経過時間

    std::vector<DirectX::XMFLOAT3> m_currentPath; // 現在の移動経路（A*結果）

    // A*アルゴリズムによる経路探索
    std::vector<DirectX::XMFLOAT3> CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage);

    // プレイヤーの視認判定
    bool CanSeePlayer(const Player* player, const Stage* stage) const;

    // 最寄りの巡回ポイントを探す
    void FindNearestCheckpoint(const Stage* stage);

    // 目標座標へ向かって移動
    void MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage);

    // アニメーションおよび描画管理
    EnemyAnimator m_animator;

    // プレイヤーの松明情報（描画時シェーダー用）
    DirectX::XMFLOAT3 m_torchPos = {0, 0, 0};
    DirectX::XMFLOAT3 m_torchColor = {1, 1, 1};
    float m_torchRange = 0.0f;
};