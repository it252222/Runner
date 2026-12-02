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

// 敵キャラクターのAI行動状態を示す列挙型
enum class EnemyState
{
    Patrol,     // 巡回
    LookAround, // 周囲を見渡す
    Chase       // プレイヤーを追跡
};

// 敵キャラクターのAI、移動、索敵、アニメーションを管理するクラス
class Enemy : public GameObject
{
private:
    // 調整用定数パラメータ
    static constexpr float SIGHT_RANGE = 10.0f;       // 敵の視界が届く距離
    static constexpr float SIGHT_ANGLE = 120.0f;      // 敵の視野角
    static constexpr float FACE_HEIGHT_OFFSET = 1.6f; // ジャンプスケア判定用の顔の高さオフセット
    static constexpr float GRAVITY = 15.0f;           // エネミーに働く重力の強さ
    static constexpr float REACH_DISTANCE = 0.5f;     // 経路の経由地に到達したとみなす距離
    static constexpr float LOOK_AROUND_TIME = 3.0f;   // 停止して周囲を見回す時間
    static constexpr float LOSE_TARGET_TIME = 4.0f;   // プレイヤーを見失ってから追跡を諦めるまでの時間
    static constexpr float MAX_HEAR_DISTANCE = 15.0f; // 足音の聞こえる範囲

public:
    Enemy();

    void Initialize(GameContext& context, DirectX::XMFLOAT3 startPos);
    void Update(GameContext& context, const Stage* stage, const Player* player);
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, bool showHitboxes = false);

    // ゲッター・セッター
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
        GameObject::SetPosition(DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z));
    };

private:
    // 内部AI・状態変数
    EnemyState m_state;           // 現在のAI行動状態
    DirectX::XMFLOAT3 m_position; // ワールド空間上の現在座標
    float m_velocityY;            // 垂直方向の落下速度
    float m_yaw;                  // 向き
    float m_patrolSpeed;          // 巡回時の移動速度
    float m_chaseSpeed;           // 追跡時の移動速度
    float m_radius;               // 当たり判定用球体の半径

    // 巡回・探索用変数
    DirectX::XMFLOAT3 m_patrolTarget;    // 現在の巡回目標地点
    bool m_hasPatrolTarget;              // 巡回目標が設定されているかどうか
    bool m_isInvestigatingSound = false; // プレイヤーの音を調査中かどうか

    float m_lookTimer; // 見回し中の経過時間タイマー
    float m_baseYaw;   // 見回し開始時の基本の向き

    DirectX::XMFLOAT3 m_lastKnownPlayerPos; // 最後に視認したプレイヤーの座標
    float m_loseTimer;                      // プレイヤーを見失ってからの経過時間タイマー

    std::vector<DirectX::XMFLOAT3> m_currentPath; // 移動経路リスト

    // 内部ヘルパー関数
    void ChooseRandomPatrolTarget(const Stage* stage, const Player* player);
    std::vector<DirectX::XMFLOAT3> CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage);
    bool CanSeePlayer(const Player* player, const Stage* stage) const;
    void MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage, const Player* player);

    // コンポーネント・リソース
    EnemyAnimator m_animator; // スケルタルアニメーションと視界コーンの描画管理

    DirectX::XMFLOAT3 m_torchPos = {0, 0, 0};   // プレイヤー等の光源位置
    DirectX::XMFLOAT3 m_torchColor = {1, 1, 1}; // 光源の色
    float m_torchRange = 0.0f;                  // 光源の照射範囲

    std::unique_ptr<DirectX::GeometricPrimitive> m_debugSphere; // デバッグ用コリジョン表示モデル
    float m_repathTimer = 0.0f;                                 // 経路再計算のクールダウンタイマー
    float m_stuckTimer = 0.0f;                                  // スタック脱出用のクールダウンタイマー
    float m_footstepTimer = 0.0f;                               // 足音の再生間隔
};