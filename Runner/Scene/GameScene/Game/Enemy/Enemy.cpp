#include "pch.h"
#include "Enemy.h"
#include <cmath>
#include <algorithm>
#include <cfloat>
#include <queue>
#include <utility>
#include "../../../../AudioManager.h"
#include <cstdlib>
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include "../GameEngine/Engine/Component/RigidBodyComponent.h"
#include "../GameEngine/Engine/Physics/PhysicsSystem.h"
#include "Scene/GameScene/Game/Component/LightComponent.h"

Enemy::Enemy()
    : GameObject("Enemy"), m_state(EnemyState::Patrol), m_position(0, 0, 0), m_velocityY(0.0f), m_yaw(0.0f),
      m_patrolSpeed(2.0f), m_chaseSpeed(4.5f), m_radius(0.4f), m_lookTimer(0.0f), m_baseYaw(0.0f),
      m_lastKnownPlayerPos(0.0f, 0.0f, 0.0f), m_loseTimer(0.0f), m_repathTimer(0.0f), m_patrolTarget(0, 0, 0),
      m_hasPatrolTarget(false), m_isInvestigatingSound(false), m_stuckTimer(0.0f)
{
    // 敵の移動・衝突判定用の球コライダーを追加
    auto* col = AddComponent<SphereColliderComponent>();
    col->offset = DirectX::XMFLOAT3(0.0f, m_radius, 0.0f);
    col->radius = m_radius;

    // 敵の物理演算用リジッドボディを追加
    auto* rb = AddComponent<RigidBodyComponent>();
    rb->useGravity = true;
    rb->isKinematic = false;
    rb->gravityScale = GRAVITY / 15.0f;
    rb->drag = 0.0f;

    // 不気味な演出として、エネミー自身に赤く光る LightComponent をアタッチ
    auto* light = AddComponent<LightComponent>();
    if (light)
    {
        light->color = {1.0f, 0.0f, 0.0f}; // 赤色の光
        light->range = 6.0f;               // 光が届く距離
        light->intensity = 2.0f;           // 光の強さ
    }
}

/**
 * @brief エネミーの初期位置を設定し、アニメーターやデバッグ用プリミティブを初期化する
 *
 * @param context ゲーム全体の共有データ
 * @param startPos エネミーの初期スポーン位置
 */
void Enemy::Initialize(GameContext& context, DirectX::XMFLOAT3 startPos)
{
    SetPosition(startPos);
    m_state = EnemyState::Patrol;
    m_velocityY = 0.0f;
    if (auto* rb = GetComponent<RigidBodyComponent>())
    {
        rb->velocity = {0.0f, 0.0f, 0.0f};
    }
    m_currentPath.clear();
    m_pathIndex = 0;
    m_hasPatrolTarget = false;
    m_isInvestigatingSound = false;
    m_stuckTimer = 0.0f;
    m_doorWaitTimer = 0.0f;
    m_doorWaitPos = {0.0f, 0.0f, 0.0f};
    m_hasDoorWaitTarget = false;

    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // アニメーターおよび視界コーンの初期化
    m_animator.Initialize(device, deviceContext, SIGHT_RANGE, SIGHT_ANGLE);
    m_debugSphere = DirectX::GeometricPrimitive::CreateSphere(deviceContext, 1.0f, 8);
}

/**
 * @brief マップ内から歩行可能なタイルをランダムに選び、巡回の目的地に設定する
 *
 * @param stage 現在のステージ情報
 * @param player プレイヤーの情報
 */
void Enemy::ChooseRandomPatrolTarget(const Stage* stage, const Player* player)
{
    if (!stage || !player)
        return;

    // 現在地とプレイヤーの階層（フロアインデックス）を取得
    int floorIdx = stage->GetFloorIndex(m_position.y);
    int playerFloorIdx = stage->GetFloorIndex(player->GetPosition().y);
    int width = stage->GetWidth();
    int height = stage->GetHeight();

    if (width <= 0 || height <= 0)
        return;

    int currentX, currentY;
    stage->WorldToGrid(m_position, currentX, currentY);

    int playerX, playerY;
    stage->WorldToGrid(player->GetPosition(), playerX, playerY);

    constexpr int MAX_ATTEMPTS = 30;
    // プレイヤーと同じ階層にいる場合、一定確率でプレイヤー周辺を索敵目標にする
    bool feelPlayerPresence = (floorIdx == playerFloorIdx) && ((rand() % 100) < 70);

    for (int i = 0; i < MAX_ATTEMPTS; ++i)
    {
        int rx, ry;

        if (feelPlayerPresence)
        {
            // プレイヤーの周囲±8マスの範囲内でランダムに目標地点を決定
            rx = playerX + (rand() % 17) - 8;
            ry = playerY + (rand() % 17) - 8;
            rx = std::max(0, std::min(width - 1, rx));
            ry = std::max(0, std::min(height - 1, ry));
        }
        else
        {
            // マップ全体からランダムにタイルを選択
            rx = rand() % width;
            ry = rand() % height;
        }

        // 選択したタイルが敵にとって歩行可能かチェック
        if (!stage->IsWallForEnemy(floorIdx, rx, ry))
        {
            int dx = rx - currentX;
            int dy = ry - currentY;

            // ある程度離れた位置をターゲットにする
            if (dx * dx + dy * dy >= 16)
            {
                DirectX::XMFLOAT3 target = stage->GridToWorld(rx, ry);
                target.y = m_position.y;
                m_patrolTarget = target;
                m_hasPatrolTarget = true;
                return;
            }
        }
    }

    // 条件に厳密に合致しない場合でも、歩行可能な場所をランダムに取得する
    for (int i = 0; i < MAX_ATTEMPTS; ++i)
    {
        int rx = rand() % width;
        int ry = rand() % height;

        if (!stage->IsWallForEnemy(floorIdx, rx, ry))
        {
            DirectX::XMFLOAT3 target = stage->GridToWorld(rx, ry);
            target.y = m_position.y;
            m_patrolTarget = target;
            m_hasPatrolTarget = true;
            return;
        }
    }
}

/**
 * @brief エネミーのAIステート、移動、およびアニメーションを毎フレーム更新する
 */
void Enemy::Update(GameContext& context, const Stage* stage, const Player* player)
{
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    // スタック脱出用のクールダウンタイマーを減算
    if (m_stuckTimer > 0.0f)
    {
        m_stuckTimer -= dt;
    }

    // プレイヤーが死亡演出中の場合はアニメーションのみ更新して処理を終了
    if (player && player->GetIsDying())
    {
        m_animator.Update(dt, true);
        return;
    }

    // プレイヤーの視認判定と、追跡中の猶予時間を計算
    bool canSee = CanSeePlayer(player, stage);
    bool hearingGrace = (!canSee && m_state == EnemyState::Chase && m_loseTimer < 2.0f);

    // 巡回中または見回し中で、プレイヤーが近くでダッシュしている場合は音を察知してその場所へ向かう
    if (player && !canSee && (m_state == EnemyState::Patrol || m_state == EnemyState::LookAround))
    {
        if (player->GetIsDashing())
        {
            DirectX::XMFLOAT3 pPos = player->GetPosition();
            float dx = pPos.x - m_position.x;
            float dz = pPos.z - m_position.z;

            // 一定範囲内でのダッシュ音を検知
            if (dx * dx + dz * dz < 12.0f * 12.0f)
            {
                m_patrolTarget = pPos;
                m_hasPatrolTarget = true;
                m_isInvestigatingSound = true;
                m_currentPath.clear();
                m_pathIndex = 0;
                m_state = EnemyState::Patrol;
            }
        }
    }

    // プレイヤーを新たに発見した場合、即座に追跡ステートへ移行
    if (canSee && m_state != EnemyState::Chase)
    {
        m_state = EnemyState::Chase;
        m_loseTimer = 0.0f;
        m_lastKnownPlayerPos = player->GetPosition();
        m_currentPath.clear();
        m_pathIndex = 0;
        m_repathTimer = 0.0f;
        m_hasPatrolTarget = false;
        m_isInvestigatingSound = false;
        m_doorWaitTimer = 0.0f;
        m_hasDoorWaitTarget = false;
    }

    // 複数の敵が存在する場合、1体でもChase状態ならChaseBGMを鳴らし、全員がPatrol/LookAroundに戻ったらGameBGMに戻すためのタイマー制御
    static EnemyState s_prevBgmState = static_cast<EnemyState>(-1);
    static float s_chaseBgmTimer = 0.0f;

    if (m_state == EnemyState::Chase)
    {
        s_chaseBgmTimer = 0.2f; // 他のパトロール中の敵がBGMを上書きしないように猶予を持たせる
        if (s_prevBgmState != EnemyState::Chase)
        {
            AudioManager::GetInstance().StopSE(L"Resources/Sounds/Enemy_Run.wav");
            AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/Chase.wav", 0.5f);
            s_prevBgmState = EnemyState::Chase;
        }
    }
    else
    {
        if (s_chaseBgmTimer > 0.0f)
        {
            s_chaseBgmTimer -= dt;
        }
        else if (s_prevBgmState != EnemyState::Patrol)
        {
            AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/GameBGM.wav", 0.5f);
            s_prevBgmState = EnemyState::Patrol;
        }
    }

    // ステート別のAI処理を実行
    switch (m_state)
    {
        case EnemyState::Patrol:
        {
            // 巡回目標がない場合は新しくランダムな目標を設定
            if (!m_hasPatrolTarget && !m_isInvestigatingSound)
            {
                ChooseRandomPatrolTarget(stage, player);
            }

            // 目標はあるが移動経路が空の場合、A*アルゴリズムで経路を計算
            if (m_hasPatrolTarget && m_pathIndex >= m_currentPath.size())
            {
                m_currentPath = CalculatePath(m_position, m_patrolTarget, stage);
                m_pathIndex = 0;
                if (m_currentPath.empty())
                {
                    DirectX::XMFLOAT3 doorPos{};
                    if (IsClosedDoorAhead(stage, m_patrolTarget, doorPos))
                    {
                        m_doorWaitPos = doorPos;
                        m_hasDoorWaitTarget = true;
                        m_doorWaitTimer = 0.0f;
                        m_state = EnemyState::DoorWait;
                        break;
                    }
                    m_hasPatrolTarget = false;
                    m_isInvestigatingSound = false;
                    break;
                }
            }

            // 計算された経路に沿って移動処理を行う
            if (m_pathIndex < m_currentPath.size())
            {
                constexpr float reachDistSq = REACH_DISTANCE * REACH_DISTANCE;

                // すでに通過した古いウェイポイントをスキップ
                while (m_pathIndex + 1 < m_currentPath.size())
                {
                    const DirectX::XMFLOAT3& currentTarget = m_currentPath[m_pathIndex];
                    float dx = currentTarget.x - m_position.x;
                    float dz = currentTarget.z - m_position.z;
                    if (dx * dx + dz * dz < reachDistSq)
                    {
                        ++m_pathIndex;
                    }
                    else
                    {
                        break;
                    }
                }

                const DirectX::XMFLOAT3& targetPos = m_currentPath[m_pathIndex];
                float dx = targetPos.x - m_position.x;
                float dz = targetPos.z - m_position.z;

                // 現在のウェイポイントに十分に近づいたか判定
                if (dx * dx + dz * dz < reachDistSq)
                {
                    ++m_pathIndex;

                    // パスがすべて消化され、最終目的地に到着した場合
                    if (m_pathIndex >= m_currentPath.size())
                    {
                        m_currentPath.clear();
                        m_pathIndex = 0;

                        if (m_isInvestigatingSound)
                        {
                            m_isInvestigatingSound = false;
                            m_hasPatrolTarget = false;
                        }

                        // 到着後は周囲を見渡すステートに移行
                        m_state = EnemyState::LookAround;
                        m_lookTimer = 0.0f;
                        m_baseYaw = m_yaw;
                        m_hasPatrolTarget = false;
                    }
                }
                else
                {
                    // 目的地へ向かって巡回速度で移動
                    MoveTowards(targetPos, m_patrolSpeed, dt, stage, player);
                }
            }
            break;
        }
        case EnemyState::LookAround:
        {
            m_lookTimer += dt;
            // 警戒して周囲を見回すように、サイン波を使って左右に首を振る
            m_yaw = m_baseYaw + std::sin(m_lookTimer * 2.0f) * 0.8f;

            // 一定時間経過したら巡回ステートに復帰
            if (m_lookTimer > LOOK_AROUND_TIME)
            {
                m_state = EnemyState::Patrol;
                m_currentPath.clear();
                m_pathIndex = 0;
            }
            break;
        }
        case EnemyState::DoorWait:
        {
            m_doorWaitTimer += dt;
            if (auto* rb = GetComponent<RigidBodyComponent>())
            {
                rb->velocity.x = 0.0f;
                rb->velocity.z = 0.0f;
            }

            if (m_hasDoorWaitTarget)
            {
                float dx = m_doorWaitPos.x - m_position.x;
                float dz = m_doorWaitPos.z - m_position.z;
                if (dx * dx + dz * dz > 0.0001f)
                {
                    m_yaw = std::atan2(dx, dz);
                }

                // 待機中にドアが開いたら巡回・経路探索を再開
                if (stage)
                {
                    int floorIdx = stage->GetFloorIndex(m_position.y);
                    int doorX = 0, doorY = 0;
                    stage->WorldToGrid(m_doorWaitPos, doorX, doorY);
                    if (!stage->HasClosedDoorAt(floorIdx, doorX, doorY))
                    {
                        m_hasDoorWaitTarget = false;
                        m_doorWaitTimer = 0.0f;
                        m_currentPath.clear();
                        m_pathIndex = 0;
                        m_state = EnemyState::Patrol;
                        break;
                    }
                }
            }

            // 一定時間経過したらパトロールへ戻る
            if (m_doorWaitTimer >= DOOR_WAIT_TIME)
            {
                m_hasDoorWaitTarget = false;
                m_doorWaitTimer = 0.0f;
                m_currentPath.clear();
                m_pathIndex = 0;
                m_hasPatrolTarget = false;
                m_isInvestigatingSound = false;
                m_state = EnemyState::Patrol;
            }
            break;
        }
        case EnemyState::Chase:
        {
            // 追跡時のBGM再生はUpdate先頭の共通処理へ移動

            m_repathTimer -= dt;

            // プレイヤーを視認しているか、直近で見失った猶予時間内の場合
            if (canSee || hearingGrace)
            {
                if (canSee)
                {
                    m_loseTimer = 0.0f; // 見えている間は見失いタイマーをリセット
                }
                else
                {
                    m_loseTimer += dt;
                }

                if (player)
                {
                    m_lastKnownPlayerPos = player->GetPosition();
                }

                int currentGoalX = 0, currentGoalY = 0;
                int newGoalX = 0, newGoalY = 0;

                bool hasRemainingPath = (m_pathIndex < m_currentPath.size());
                bool nextWaypointBlockedByDoor = false;
                if (hasRemainingPath && stage)
                {
                    stage->WorldToGrid(m_currentPath.back(), currentGoalX, currentGoalY);

                    int floorIdx = stage->GetFloorIndex(m_position.y);
                    int wpX = 0, wpY = 0;
                    stage->WorldToGrid(m_currentPath[m_pathIndex], wpX, wpY);
                    nextWaypointBlockedByDoor = stage->HasClosedDoorAt(floorIdx, wpX, wpY);
                }
                if (stage)
                {
                    stage->WorldToGrid(m_lastKnownPlayerPos, newGoalX, newGoalY);
                }

                // 経路再計算の頻度を制限し、A*の演算によるカクつきを防止（閉まったドアに向かっている最中は即座に別ルートへ移らない）
                if (!nextWaypointBlockedByDoor &&
                    (!hasRemainingPath ||
                     (m_repathTimer <= 0.0f && (currentGoalX != newGoalX || currentGoalY != newGoalY))))
                {
                    m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                    m_pathIndex = 0;
                    m_repathTimer = 1.2f;
                    if (m_currentPath.empty())
                    {
                        DirectX::XMFLOAT3 doorPos{};
                        if (IsClosedDoorAhead(stage, m_lastKnownPlayerPos, doorPos))
                        {
                            m_doorWaitPos = doorPos;
                            m_hasDoorWaitTarget = true;
                            m_doorWaitTimer = 0.0f;
                            m_state = EnemyState::DoorWait;
                            break;
                        }
                    }
                }
            }
            else
            {
                // 完全に視界から外れて猶予時間も過ぎた場合
                m_loseTimer += dt;

                if (m_pathIndex >= m_currentPath.size() && m_repathTimer <= 0.0f)
                {
                    m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                    m_pathIndex = 0;
                    m_repathTimer = 1.2f;
                    if (m_currentPath.empty())
                    {
                        DirectX::XMFLOAT3 doorPos{};
                        if (IsClosedDoorAhead(stage, m_lastKnownPlayerPos, doorPos))
                        {
                            m_doorWaitPos = doorPos;
                            m_hasDoorWaitTarget = true;
                            m_doorWaitTimer = 0.0f;
                            m_state = EnemyState::DoorWait;
                            break;
                        }
                    }
                }
            }

            // 追跡経路に沿った移動処理
            if (m_pathIndex < m_currentPath.size())
            {
                constexpr float chaseReachDistSq = 1.2f * 1.2f;

                while (m_pathIndex + 1 < m_currentPath.size())
                {
                    const DirectX::XMFLOAT3& currentTarget = m_currentPath[m_pathIndex];
                    if (stage)
                    {
                        int floorIdx = stage->GetFloorIndex(m_position.y);
                        int wpX = 0, wpY = 0;
                        stage->WorldToGrid(currentTarget, wpX, wpY);
                        if (stage->HasClosedDoorAt(floorIdx, wpX, wpY))
                        {
                            break;
                        }
                    }
                    float dx = currentTarget.x - m_position.x;
                    float dz = currentTarget.z - m_position.z;
                    if (dx * dx + dz * dz < chaseReachDistSq)
                    {
                        ++m_pathIndex;
                    }
                    else
                    {
                        break;
                    }
                }

                const DirectX::XMFLOAT3& targetPos = m_currentPath[m_pathIndex];
                bool isTargetClosedDoor = false;
                if (stage)
                {
                    int floorIdx = stage->GetFloorIndex(m_position.y);
                    int wpX = 0, wpY = 0;
                    stage->WorldToGrid(targetPos, wpX, wpY);
                    isTargetClosedDoor = stage->HasClosedDoorAt(floorIdx, wpX, wpY);
                }
                float dx = targetPos.x - m_position.x;
                float dz = targetPos.z - m_position.z;

                if (!isTargetClosedDoor && dx * dx + dz * dz < chaseReachDistSq)
                {
                    ++m_pathIndex;
                }

                if (m_pathIndex < m_currentPath.size())
                    MoveTowards(m_currentPath[m_pathIndex], m_chaseSpeed, dt, stage, player);
                else
                    MoveTowards(m_lastKnownPlayerPos, m_chaseSpeed, dt, stage, player);
            }
            else
            {
                if (!canSee && !hearingGrace)
                {
                    m_state = EnemyState::LookAround;
                    m_lookTimer = 0.0f;
                    m_baseYaw = m_yaw;
                    m_hasPatrolTarget = false;
                }
                else
                {
                    MoveTowards(m_lastKnownPlayerPos, m_chaseSpeed, dt, stage, player);
                }
            }

            // 一定時間プレイヤーを見失い続けた場合、追跡を諦めて見回し状態に戻る
            if (m_state == EnemyState::Chase && m_loseTimer > LOSE_TARGET_TIME)
            {
                m_state = EnemyState::LookAround;
                m_lookTimer = 0.0f;
                m_baseYaw = m_yaw;
                m_currentPath.clear();
                m_pathIndex = 0;
                m_hasPatrolTarget = false;
            }
            break;
        }
    }

    // アニメーターの更新を進行
    m_animator.Update(dt, false);
}

/**
 * @brief エネミーの3Dモデル、視界コーン、およびヒットボックスを描画する
 */
void Enemy::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, bool showHitboxes)
{
    DirectX::XMFLOAT3 lightPos = m_torchPos;
    DirectX::XMFLOAT3 lightColor = m_torchColor;
    float lightRange = m_torchRange;

    // アタッチされた LightComponent から光源情報を取得して反映
    if (auto* lightComp = GetComponent<LightComponent>())
    {
        if (lightComp->enabled)
        {
            lightPos = DirectX::XMFLOAT3(m_position.x, m_position.y + 1.2f, m_position.z);
            lightColor = lightComp->color;
            lightRange = lightComp->range;
        }
    }

    // スキンドメッシュと視界コーンの描画を実行
    m_animator.Render(context, view, proj, m_position, m_yaw, lightPos, lightColor, lightRange);

    // デバッグ用の当たり判定描画が有効な場合のみ描画
    if (showHitboxes && m_debugSphere)
    {
        if (auto* collider = GetComponent<SphereColliderComponent>())
        {
            auto sphere = collider->GetWorldSphere(m_position);
            auto debugWorld = DirectX::SimpleMath::Matrix::CreateScale(sphere.Radius * 2.0f) *
                              DirectX::SimpleMath::Matrix::CreateTranslation(sphere.Center);
            m_debugSphere->Draw(debugWorld, view, proj, DirectX::Colors::Red, nullptr, true);
        }
    }
}

/**
 * @brief A*アルゴリズムを用いて、障害物を考慮した最短移動経路を計算する
 */
std::vector<DirectX::XMFLOAT3> Enemy::CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage)
{
    std::vector<DirectX::XMFLOAT3> path;
    if (!stage)
        return path;

    int startX, startY, goalX, goalY;

    // ワールド座標をグリッド座標系に変換
    stage->WorldToGrid(start, startX, startY);
    stage->WorldToGrid(goal, goalX, goalY);

    int startF = stage->GetFloorIndex(start.y);
    int goalF = stage->GetFloorIndex(goal.y);

    // 階段付近にいる場合の階層補正処理
    if (startF > 0)
    {
        int tileBelow = stage->GetTile(startF - 1, startX, startY);
        if (tileBelow >= Stage::TILE_STAIRS_N && tileBelow <= Stage::TILE_STAIRS_W)
            startF--;
    }
    if (goalF > 0)
    {
        int tileBelow = stage->GetTile(goalF - 1, goalX, goalY);
        if (tileBelow >= Stage::TILE_STAIRS_N && tileBelow <= Stage::TILE_STAIRS_W)
            goalF--;
    }

    // 指定位置が壁の中だった場合、周囲から歩行可能な安全なタイルを探すラムダ式
    auto findWalkable = [&](int f, int& x, int& y)
    {
        if (!stage->IsWallForEnemy(f, x, y))
            return;
        constexpr int search_dx[] = {0, 1, 0, -1, 1, -1, 1, -1};
        constexpr int search_dy[] = {-1, 0, 1, 0, -1, -1, 1, 1};
        for (int i = 0; i < 8; ++i)
        {
            if (!stage->IsWallForEnemy(f, x + search_dx[i], y + search_dy[i]))
            {
                x += search_dx[i];
                y += search_dy[i];
                return;
            }
        }
    };

    findWalkable(startF, startX, startY);
    findWalkable(goalF, goalX, goalY);

    const int width = stage->GetWidth();
    const int height = stage->GetHeight();
    const int floorStride = width * height;
    if (floorStride <= 0)
        return path;

    const int maxFloor = std::max(startF, goalF) + 2;
    const int totalNodes = maxFloor * floorStride;
    auto GetIndex = [floorStride, width](int f, int x, int y) { return f * floorStride + y * width + x; };

    const int startIndex = GetIndex(startF, startX, startY);
    const int goalIndex = GetIndex(goalF, goalX, goalY);
    if (startIndex < 0 || startIndex >= totalNodes || goalIndex < 0 || goalIndex >= totalNodes)
        return path;

    // すでに目的地にいる場合はそのままゴールを返す
    if (startIndex == goalIndex)
    {
        path.push_back(goal);
        return path;
    }

    // 探索用のフラットバッファ（ハッシュマップのヒープ割り当てを回避）
    using NodeEntry = std::pair<float, int>;
    std::priority_queue<NodeEntry, std::vector<NodeEntry>, std::greater<NodeEntry>> openSet;
    std::vector<int> cameFrom(totalNodes, -1);
    std::vector<float> gScore(totalNodes, FLT_MAX);

    gScore[startIndex] = 0.0f;
    openSet.push({0.0f, startIndex});

    // 8方向の移動ベクトル
    constexpr int dx[] = {0, 1, 0, -1, 1, -1, -1, 1};
    constexpr int dy[] = {-1, 0, 1, 0, -1, -1, 1, 1};

    while (!openSet.empty())
    {
        const float currentFScore = openSet.top().first;
        const int current = openSet.top().second;
        openSet.pop();

        // ゴールに到達した場合、経路を逆順にたどってパスリストを構築
        if (current == goalIndex)
        {
            int curr = goalIndex;
            while (curr != startIndex && curr >= 0)
            {
                int rem = curr % floorStride;
                int cy = rem / width;
                int cx = rem % width;

                DirectX::XMFLOAT3 p = (curr == goalIndex) ? goal : stage->GridToWorld(cx, cy);
                path.push_back(p);
                curr = cameFrom[curr];
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        const int cf = current / floorStride;
        const int rem = current % floorStride;
        const int cy = rem / width;
        const int cx = rem % width;

        // すでに短い経路が見つかっている古いエントリはスキップ
        const float currentH =
            static_cast<float>(std::max(std::abs(cx - goalX), std::abs(cy - goalY)) + std::abs(cf - goalF) * 2);
        if (currentFScore > gScore[current] + currentH + 1e-4f)
            continue;

        const int currentTile = stage->GetTile(cf, cx, cy);
        const bool isCurrentStairs = (currentTile >= Stage::TILE_STAIRS_N && currentTile <= Stage::TILE_STAIRS_W);
        const float tentative_g = gScore[current] + 1.0f;

        // 隣接するタイルの走査と階段移動の判定
        for (int i = 0; i < 8; ++i)
        {
            if (isCurrentStairs && i >= 4)
            {
                continue;
            }

            int nx = cx + dx[i];
            int ny = cy + dy[i];
            int nf = cf;

            if (i < 4)
            {
                if (currentTile == Stage::TILE_STAIRS_N && i == 0)
                {
                    nf = cf + 1;
                }
                else if (currentTile == Stage::TILE_STAIRS_S && i == 2)
                {
                    nf = cf + 1;
                }
                else if (currentTile == Stage::TILE_STAIRS_E && i == 1)
                {
                    nf = cf + 1;
                }
                else if (currentTile == Stage::TILE_STAIRS_W && i == 3)
                {
                    nf = cf + 1;
                }

                if (cf > 0)
                {
                    int tileBelowTarget = stage->GetTile(cf - 1, nx, ny);
                    if (tileBelowTarget == Stage::TILE_STAIRS_N && i == 2)
                    {
                        nf = cf - 1;
                    }
                    else if (tileBelowTarget == Stage::TILE_STAIRS_S && i == 0)
                    {
                        nf = cf - 1;
                    }
                    else if (tileBelowTarget == Stage::TILE_STAIRS_E && i == 3)
                    {
                        nf = cf - 1;
                    }
                    else if (tileBelowTarget == Stage::TILE_STAIRS_W && i == 1)
                    {
                        nf = cf - 1;
                    }
                }
            }
            else
            {
                // 斜め移動時の壁すり抜けを防止
                if (stage->IsWallForEnemy(cf, cx, ny) || stage->IsWallForEnemy(cf, nx, cy))
                {
                    continue;
                }
            }

            if (nf < 0 || nf >= maxFloor)
                continue;

            int nextTile = stage->GetTile(nf, nx, ny);
            bool isNextStairs = (nextTile >= Stage::TILE_STAIRS_N && nextTile <= Stage::TILE_STAIRS_W);
            if (isNextStairs && i >= 4)
            {
                continue;
            }

            if (!stage->IsWallForEnemy(nf, nx, ny))
            {
                int neighbor = GetIndex(nf, nx, ny);
                if (neighbor >= 0 && neighbor < totalNodes && tentative_g < gScore[neighbor])
                {
                    cameFrom[neighbor] = current;
                    gScore[neighbor] = tentative_g;
                    // ヒューリスティック関数
                    float h = static_cast<float>(std::max(std::abs(nx - goalX), std::abs(ny - goalY)) +
                                                 std::abs(nf - goalF) * 2);
                    openSet.push({tentative_g + h, neighbor});
                }
            }
        }
    }
    return path;
}

/**
 * @brief プレイヤーがエネミーの視界範囲・視野角内、または障害物なしで捉えられる距離にいるかを判定する
 */
bool Enemy::CanSeePlayer(const Player* player, const Stage* stage) const
{
    if (!player || !stage)
        return false;

    // 異なる階層にいる場合は視認できない
    if (stage->GetFloorIndex(m_position.y) != stage->GetFloorIndex(player->GetPosition().y))
        return false;

    DirectX::XMFLOAT3 pPos = player->GetPosition();
    float dx = pPos.x - m_position.x, dy = pPos.y - m_position.y, dz = pPos.z - m_position.z;
    float distSq = dx * dx + dy * dy + dz * dz;

    // 追跡中の状態のときは視界範囲が2倍に拡大される
    float effectiveSightRange = (m_state == EnemyState::Chase) ? (SIGHT_RANGE * 2.0f) : SIGHT_RANGE;

    if (distSq > effectiveSightRange * effectiveSightRange)
        return false;

    // 近接サークル内、または完全重複時は視野角を無視して視認判定へ
    constexpr float PROXIMITY_RADIUS = 0.5f * 4.0f;
    bool inSightCone = (distSq <= PROXIMITY_RADIUS * PROXIMITY_RADIUS);

    if (!inSightCone)
    {
        float dist = std::sqrt(distSq);
        if (dist <= 0.0f)
        {
            inSightCone = true;
        }
        else
        {
            // 視界の向きによる視野角判定
            float invDist = 1.0f / dist;
            float dirX = dx * invDist, dirZ = dz * invDist;
            float forwardX = std::sin(m_yaw), forwardZ = std::cos(m_yaw);
            float dotProduct = (dirX * forwardX) + (dirZ * forwardZ);
            constexpr float halfAngleRad = DirectX::XMConvertToRadians(SIGHT_ANGLE * 0.5f);
            float threshold = std::cos(halfAngleRad);
            inSightCone = (dotProduct >= threshold);
        }
    }

    if (!inSightCone)
        return false;

    DirectX::XMFLOAT3 eyePos(m_position.x, m_position.y + m_radius, m_position.z);
    DirectX::XMFLOAT3 targetPos = player->GetCamera()->GetPosition();

    // 視界の間に壁などの障害物がない場合のみ視認成功とする
    return !stage->RayCastWall(eyePos, targetPos);
}

/**
 * @brief 進行方向や隣接マスに閉まっているドアが存在するか判定する
 */
bool Enemy::IsClosedDoorAhead(const Stage* stage, const DirectX::XMFLOAT3& targetPos,
                              DirectX::XMFLOAT3& outDoorPos) const
{
    if (!stage)
        return false;

    const int floorIdx = stage->GetFloorIndex(m_position.y);
    int curX = 0, curY = 0;
    stage->WorldToGrid(m_position, curX, curY);

    int tgtX = 0, tgtY = 0;
    stage->WorldToGrid(targetPos, tgtX, tgtY);

    // 現在マスからターゲット方向へ1マス先を算出
    const int stepX = (tgtX > curX) ? 1 : ((tgtX < curX) ? -1 : 0);
    const int stepY = (tgtY > curY) ? 1 : ((tgtY < curY) ? -1 : 0);

    // 現在向いている前方方向（1.5m先）のグリッドも確認
    const DirectX::XMFLOAT3 frontPos(m_position.x + std::sin(m_yaw) * 1.5f, m_position.y,
                                     m_position.z + std::cos(m_yaw) * 1.5f);
    int frontX = 0, frontY = 0;
    stage->WorldToGrid(frontPos, frontX, frontY);

    const int checkCoords[5][2] = {
        {curX + stepX, curY + stepY}, {curX + stepX, curY}, {curX, curY + stepY}, {frontX, frontY}, {tgtX, tgtY}};

    for (const auto& c : checkCoords)
    {
        if (std::abs(c[0] - curX) > 1 || std::abs(c[1] - curY) > 1)
            continue;

        if (stage->HasClosedDoorAt(floorIdx, c[0], c[1]))
        {
            outDoorPos = stage->GridToWorld(c[0], c[1]);
            outDoorPos.y = m_position.y;
            return true;
        }
    }
    return false;
}

/**
 * @brief 指定された目標座標に向かって移動し、壁や床とのコリジョン衝突判定を行う
 */
void Enemy::MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage, const Player* player)
{
    auto* collider = GetComponent<SphereColliderComponent>();
    auto* rigidBody = GetComponent<RigidBodyComponent>();

    float dx = targetPos.x - m_position.x;
    float dz = targetPos.z - m_position.z;
    float distSq = dx * dx + dz * dz;

    DirectX::XMFLOAT3 oldPos = m_position;

    if (distSq > 0.0f)
    {
        float dist = std::sqrt(distSq);
        // ターゲットの方向を向くようにYaw角を更新
        m_yaw = std::atan2(dx, dz);

        if (rigidBody)
        {
            float invDist = speed / dist;
            rigidBody->velocity.x = dx * invDist;
            rigidBody->velocity.z = dz * invDist;
        }
    }
    else if (rigidBody)
    {
        rigidBody->velocity.x = 0.0f;
        rigidBody->velocity.z = 0.0f;
    }

    // リジッドボディの速度に基づき、PhysicsSystemで壁・床の衝突判定と重力計算を実行
    if (rigidBody)
    {
        PhysicsSystem::ResolveMovement(rigidBody, collider, m_position, dt, stage);
        m_velocityY = rigidBody->velocity.y;
    }

    GameObject::SetPosition(DirectX::SimpleMath::Vector3(m_position.x, m_position.y, m_position.z));

    if (distSq > 0.0f)
    {
        // 足音再生処理とスタック判定
        float movedDistSq = (m_position.x - oldPos.x) * (m_position.x - oldPos.x) +
                            (m_position.z - oldPos.z) * (m_position.z - oldPos.z);

        if (movedDistSq > 0.0001f)
        {
            // 実際に移動できた場合、タイマーを進める
            m_footstepTimer -= dt;
            if (m_footstepTimer <= 0.0f)
            {
                // 歩きか走りかで再生する効果音と間隔を変える
                bool isRunning = (m_state == EnemyState::Chase);
                m_footstepTimer = isRunning ? 0.35f : 0.6f;

                // プレイヤーとの距離を計算
                float volume = 0.0f;
                if (player)
                {
                    DirectX::XMFLOAT3 pPos = player->GetPosition();
                    float pdx = pPos.x - m_position.x;
                    float pdy = pPos.y - m_position.y;
                    float pdz = pPos.z - m_position.z;
                    float playerDistSq = pdx * pdx + pdy * pdy + pdz * pdz;

                    constexpr float maxHearDistSq = MAX_HEAR_DISTANCE * MAX_HEAR_DISTANCE;
                    if (playerDistSq < maxHearDistSq)
                    {
                        float playerDist = std::sqrt(playerDistSq);

                        // 近づくほど音量を上げる
                        volume = std::max(0.0f, 1.0f - (playerDist / MAX_HEAR_DISTANCE));

                        // 基礎音量の調整（例: 最大1.5倍まで）
                        volume *= 1.5f;
                    }
                }

                if (volume > 0.01f) // 音が聞こえる距離にいる場合のみ鳴らす
                {
                    if (isRunning)
                    {
                        AudioManager::GetInstance().PlaySE(L"Resources/Sounds/Enemy_Run.wav", volume);
                    }
                    else
                    {
                        AudioManager::GetInstance().PlaySE(L"Resources/Sounds/Enemy_Walk.wav", volume);
                    }
                }
            }
        }
        else if (speed > 0.0f)
        {
            // 移動を試みたがほとんど位置が変わっていない場合スタックと判定
            m_position = oldPos;
            GameObject::SetPosition(DirectX::SimpleMath::Vector3(m_position.x, m_position.y, m_position.z));

            // 閉まっているドアで阻まれた場合は、すぐに別ルートへ移らずドア前で待機する
            DirectX::XMFLOAT3 doorPos{};
            if (IsClosedDoorAhead(stage, targetPos, doorPos))
            {
                m_doorWaitPos = doorPos;
                m_hasDoorWaitTarget = true;
                m_doorWaitTimer = 0.0f;
                m_currentPath.clear();
                m_pathIndex = 0;
                m_state = EnemyState::DoorWait;
                if (rigidBody)
                {
                    rigidBody->velocity.x = 0.0f;
                    rigidBody->velocity.z = 0.0f;
                }
                return;
            }

            if (m_stuckTimer <= 0.0f)
            {
                // スタック状態から抜け出すため経路をクリアして再探索
                m_currentPath.clear();
                m_pathIndex = 0;
                m_hasPatrolTarget = false;
                m_isInvestigatingSound = false;

                if (m_state == EnemyState::Chase)
                {
                    m_state = EnemyState::Patrol;
                }

                m_stuckTimer = 1.0f;
            }
        }
    }
}