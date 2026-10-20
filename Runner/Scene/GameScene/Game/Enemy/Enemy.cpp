#include "pch.h"
#include "Enemy.h"
#include <cmath>
#include <algorithm>
#include <tuple>
#include "../../../../AudioManager.h"
#include <cstdlib>
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include "Scene/GameScene/Game/Component/LightComponent.h"

using namespace DirectX;

/**
 * @brief Enemyクラスのコンストラクタ。AIステートやコライダー、赤色のLightComponentの初期化を行います。
 */
Enemy::Enemy()
    : GameObject("Enemy"), m_state(EnemyState::Patrol), m_position(0, 0, 0), m_velocityY(0.0f), m_yaw(0.0f),
      m_patrolSpeed(2.0f), m_chaseSpeed(4.5f), m_radius(0.4f), m_lookTimer(0.0f), m_baseYaw(0.0f),
      m_lastKnownPlayerPos(0.0f, 0.0f, 0.0f), m_loseTimer(0.0f), m_repathTimer(0.0f), m_patrolTarget(0, 0, 0),
      m_hasPatrolTarget(false), m_isInvestigatingSound(false), m_stuckTimer(0.0f)
{
    // デフォルトの球コライダーをコンポーネントとしてアタッチ
    auto* col = AddComponent<SphereColliderComponent>();
    col->offset = DirectX::XMFLOAT3(0.0f, m_radius, 0.0f);
    col->radius = m_radius;

    // エネミー自身に赤く光る LightComponent を直接アタッチする（不気味な光源演出）
    auto* light = AddComponent<LightComponent>();
    if (light)
    {
        light->color = {1.0f, 0.0f, 0.0f}; // 赤色
        light->range = 6.0f;               // 光の届く範囲
        light->intensity = 2.0f;           // 光の強さ
    }
}

/**
 * @brief エネミーの初期座標を設定し、アニメーターなど内部コンポーネントを初期化します。
 */
void Enemy::Initialize(GameContext& context, XMFLOAT3 startPos)
{
    m_position = startPos;
    m_state = EnemyState::Patrol;
    m_velocityY = 0.0f;
    m_currentPath.clear();
    m_hasPatrolTarget = false;
    m_isInvestigatingSound = false;
    m_stuckTimer = 0.0f;

    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // アニメーターの初期化（視界範囲などの描画用）
    m_animator.Initialize(device, deviceContext, SIGHT_RANGE, SIGHT_ANGLE);
    m_debugSphere = DirectX::GeometricPrimitive::CreateSphere(context.deviceResources.GetD3DDeviceContext(), 1.0f, 8);
}

/**
 * @brief マップ内から歩行可能マスを選び、巡回の目的地に設定します。
 */
void Enemy::ChooseRandomPatrolTarget(const Stage* stage, const Player* player)
{
    if (!stage || !player)
        return;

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

    const int MAX_ATTEMPTS = 30;
    bool feelPlayerPresence = (floorIdx == playerFloorIdx) && ((rand() % 100) < 70);

    for (int i = 0; i < MAX_ATTEMPTS; ++i)
    {
        int rx, ry;

        if (feelPlayerPresence)
        {
            rx = playerX + (rand() % 17) - 8;
            ry = playerY + (rand() % 17) - 8;
            rx = std::max(0, std::min(width - 1, rx));
            ry = std::max(0, std::min(height - 1, ry));
        }
        else
        {
            rx = rand() % width;
            ry = rand() % height;
        }

        if (!stage->IsWallForEnemy(floorIdx, rx, ry))
        {
            int dx = rx - currentX;
            int dy = ry - currentY;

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
 * @brief エネミーのAI更新、移動処理、およびアニメーションの更新を行います。
 */
void Enemy::Update(GameContext& context, const Stage* stage, const Player* player)
{
    float dt = float(context.timer.GetElapsedSeconds());

    if (m_stuckTimer > 0.0f)
    {
        m_stuckTimer -= dt;
    }

    if (player && player->GetIsDying())
    {
        m_animator.Update(dt, true);
        return;
    }

    bool canSee = CanSeePlayer(player, stage);
    bool hearingGrace = (!canSee && m_state == EnemyState::Chase && m_loseTimer < 2.0f);

    if (!canSee && (m_state == EnemyState::Patrol || m_state == EnemyState::LookAround))
    {
        if (player->GetIsDashing())
        {
            DirectX::XMFLOAT3 pPos = player->GetPosition();
            float dx = pPos.x - m_position.x;
            float dz = pPos.z - m_position.z;

            if (dx * dx + dz * dz < 12.0f * 12.0f)
            {
                m_patrolTarget = pPos;
                m_hasPatrolTarget = true;
                m_isInvestigatingSound = true;
                m_currentPath.clear();
                m_state = EnemyState::Patrol;
            }
        }
    }

    if (canSee && m_state != EnemyState::Chase)
    {
        m_state = EnemyState::Chase;
        m_loseTimer = 0.0f;
        m_lastKnownPlayerPos = player->GetPosition();
        m_currentPath.clear();
        m_repathTimer = 0.0f;
        m_hasPatrolTarget = false;
        m_isInvestigatingSound = false;
    }

    switch (m_state)
    {
        case EnemyState::Patrol:
        {
            // BGMの重複再生を防ぐ最適化
            static EnemyState s_prevBgmState = (EnemyState)-1;
            if (s_prevBgmState != EnemyState::Patrol)
            {
                AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/GameBGM.wav", 0.5f);
                s_prevBgmState = EnemyState::Patrol;
            }

            if (!m_hasPatrolTarget && !m_isInvestigatingSound)
            {
                ChooseRandomPatrolTarget(stage, player);
            }

            if (m_hasPatrolTarget && m_currentPath.empty())
            {
                m_currentPath = CalculatePath(m_position, m_patrolTarget, stage);
                if (m_currentPath.empty())
                {
                    m_hasPatrolTarget = false;
                    m_isInvestigatingSound = false;
                    break;
                }
            }

            if (!m_currentPath.empty())
            {
                while (m_currentPath.size() > 1)
                {
                    DirectX::XMFLOAT3 currentTarget = m_currentPath.front();
                    float dx = currentTarget.x - m_position.x;
                    float dz = currentTarget.z - m_position.z;
                    if (dx * dx + dz * dz < REACH_DISTANCE * REACH_DISTANCE)
                    {
                        m_currentPath.erase(m_currentPath.begin());
                    }
                    else
                    {
                        break;
                    }
                }

                DirectX::XMFLOAT3 targetPos = m_currentPath.front();
                float dx = targetPos.x - m_position.x;
                float dz = targetPos.z - m_position.z;

                if (sqrt(dx * dx + dz * dz) < REACH_DISTANCE)
                {
                    m_currentPath.erase(m_currentPath.begin());

                    if (m_currentPath.empty())
                    {
                        if (m_isInvestigatingSound)
                        {
                            m_isInvestigatingSound = false;
                            m_hasPatrolTarget = false;
                        }

                        m_state = EnemyState::LookAround;
                        m_lookTimer = 0.0f;
                        m_baseYaw = m_yaw;
                        m_hasPatrolTarget = false;
                    }
                }
                else
                {
                    MoveTowards(targetPos, m_patrolSpeed, dt, stage);
                }
            }
            break;
        }
        case EnemyState::LookAround:
        {
            m_lookTimer += dt;
            m_yaw = m_baseYaw + sin(m_lookTimer * 2.0f) * 0.8f;

            if (m_lookTimer > LOOK_AROUND_TIME)
            {
                m_state = EnemyState::Patrol;
                m_currentPath.clear();
            }
            break;
        }
        case EnemyState::Chase:
        {
            // BGMの重複再生を防ぐ最適化
            static EnemyState s_prevBgmState = (EnemyState)-1;
            if (s_prevBgmState != EnemyState::Chase)
            {
                AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/Chase.wav", 0.5f);
                s_prevBgmState = EnemyState::Chase;
            }

            m_repathTimer -= dt;

            if (canSee || hearingGrace)
            {
                if (canSee)
                {
                    m_loseTimer = 0.0f;
                }
                else
                {
                    m_loseTimer += dt;
                }

                m_lastKnownPlayerPos = player->GetPosition();

                int currentGoalX = 0, currentGoalY = 0;
                int newGoalX = 0, newGoalY = 0;

                if (!m_currentPath.empty())
                {
                    stage->WorldToGrid(m_currentPath.back(), currentGoalX, currentGoalY);
                }
                stage->WorldToGrid(player->GetPosition(), newGoalX, newGoalY);

                // ★ 改善：再計算頻度を 1.2秒 に引き上げ、A*アルゴリズムの重い計算によるカクつきを大幅に軽減
                if (m_currentPath.empty() ||
                    (m_repathTimer <= 0.0f && (currentGoalX != newGoalX || currentGoalY != newGoalY)))
                {
                    m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                    m_repathTimer = 1.2f;
                }
            }
            else
            {
                m_loseTimer += dt;

                if (m_currentPath.empty() && m_repathTimer <= 0.0f)
                {
                    m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                    m_repathTimer = 1.2f;
                }
            }

            if (!m_currentPath.empty())
            {
                while (m_currentPath.size() > 1)
                {
                    DirectX::XMFLOAT3 currentTarget = m_currentPath.front();
                    float dx = currentTarget.x - m_position.x;
                    float dz = currentTarget.z - m_position.z;
                    if (dx * dx + dz * dz < 1.2f * 1.2f)
                    {
                        m_currentPath.erase(m_currentPath.begin());
                    }
                    else
                    {
                        break;
                    }
                }

                DirectX::XMFLOAT3 targetPos = m_currentPath.front();
                float dx = targetPos.x - m_position.x;
                float dz = targetPos.z - m_position.z;

                if (sqrt(dx * dx + dz * dz) < 1.2f)
                {
                    m_currentPath.erase(m_currentPath.begin());
                }

                if (!m_currentPath.empty())
                    MoveTowards(m_currentPath.front(), m_chaseSpeed, dt, stage);
                else
                    MoveTowards(m_lastKnownPlayerPos, m_chaseSpeed, dt, stage);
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
                    MoveTowards(m_lastKnownPlayerPos, m_chaseSpeed, dt, stage);
                }
            }

            if (m_loseTimer > LOSE_TARGET_TIME)
            {
                m_state = EnemyState::LookAround;
                m_lookTimer = 0.0f;
                m_baseYaw = m_yaw;
                m_currentPath.clear();
                m_hasPatrolTarget = false;
            }
            break;
        }
    }

    m_animator.Update(dt, false);
}

/**
 * @brief エネミーの3Dモデルを描画します。
 */
void Enemy::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, bool showHitboxes)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    DirectX::XMFLOAT3 lightPos = m_torchPos;
    DirectX::XMFLOAT3 lightColor = m_torchColor;
    float lightRange = m_torchRange;

    if (auto* lightComp = GetComponent<LightComponent>())
    {
        if (lightComp->enabled)
        {
            lightPos = DirectX::XMFLOAT3(m_position.x, m_position.y + 1.2f, m_position.z);
            lightColor = lightComp->color;
            lightRange = lightComp->range;
        }
    }

    m_animator.Render(deviceContext, context.commonStates, view, proj, m_position, m_yaw, lightPos, lightColor,
                      lightRange);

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
 * @brief A*アルゴリズムを用いて経路探索を行います。
 */
std::vector<DirectX::XMFLOAT3> Enemy::CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage)
{
    std::vector<DirectX::XMFLOAT3> path;
    int startX, startY, goalX, goalY;

    stage->WorldToGrid(start, startX, startY);
    stage->WorldToGrid(goal, goalX, goalY);

    int startF = stage->GetFloorIndex(start.y);
    int goalF = stage->GetFloorIndex(goal.y);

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

    auto findWalkable = [&](int f, int x, int y) -> std::tuple<int, int, int>
    {
        if (!stage->IsWallForEnemy(f, x, y))
            return {f, x, y};
        int search_dx[] = {0, 1, 0, -1, 1, -1, 1, -1};
        int search_dy[] = {-1, 0, 1, 0, -1, -1, 1, 1};
        for (int i = 0; i < 8; ++i)
        {
            if (!stage->IsWallForEnemy(f, x + search_dx[i], y + search_dy[i]))
                return {f, x + search_dx[i], y + search_dy[i]};
        }
        return {f, x, y};
    };

    auto startT = findWalkable(startF, startX, startY);
    startF = std::get<0>(startT);
    startX = std::get<1>(startT);
    startY = std::get<2>(startT);

    auto goalT = findWalkable(goalF, goalX, goalY);
    goalF = std::get<0>(goalT);
    goalX = std::get<1>(goalT);
    goalY = std::get<2>(goalT);

    int width = stage->GetWidth();
    int height = stage->GetHeight();
    auto GetIndex = [width, height](int f, int x, int y) { return f * (width * height) + y * width + x; };

    int startIndex = GetIndex(startF, startX, startY);
    int goalIndex = GetIndex(goalF, goalX, goalY);

    if (startIndex == goalIndex)
    {
        path.push_back(goal);
        return path;
    }

    std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<std::pair<float, int>>>
        openSet;
    std::unordered_map<int, int> cameFrom;
    std::unordered_map<int, float> gScore;

    gScore[startIndex] = 0.0f;
    openSet.push({0.0f, startIndex});

    int dx[] = {0, 1, 0, -1, 1, -1, -1, 1};
    int dy[] = {-1, 0, 1, 0, -1, -1, 1, 1};

    while (!openSet.empty())
    {
        int current = openSet.top().second;
        openSet.pop();

        if (current == goalIndex)
        {
            int curr = goalIndex;
            while (curr != startIndex)
            {
                int rem = curr % (width * height);
                int cy = rem / width;
                int cx = rem % width;

                DirectX::XMFLOAT3 p = stage->GridToWorld(cx, cy);
                if (curr == goalIndex)
                    p = goal;

                path.push_back(p);
                curr = cameFrom[curr];
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        int cf = current / (width * height);
        int rem = current % (width * height);
        int cy = rem / width;
        int cx = rem % width;

        std::vector<std::tuple<int, int, int>> neighbors;

        int currentTile = stage->GetTile(cf, cx, cy);
        bool isCurrentStairs = (currentTile >= Stage::TILE_STAIRS_N && currentTile <= Stage::TILE_STAIRS_W);

        for (int i = 0; i < 8; ++i)
        {
            if (isCurrentStairs && i >= 4)
                continue;

            int nx = cx + dx[i];
            int ny = cy + dy[i];
            int nf = cf;

            if (i < 4)
            {
                if (currentTile == Stage::TILE_STAIRS_N && i == 0)
                    nf = cf + 1;
                else if (currentTile == Stage::TILE_STAIRS_S && i == 2)
                    nf = cf + 1;
                else if (currentTile == Stage::TILE_STAIRS_E && i == 1)
                    nf = cf + 1;
                else if (currentTile == Stage::TILE_STAIRS_W && i == 3)
                    nf = cf + 1;

                int tileBelowTarget = stage->GetTile(cf - 1, nx, ny);
                if (tileBelowTarget == Stage::TILE_STAIRS_N && i == 2)
                    nf = cf - 1;
                else if (tileBelowTarget == Stage::TILE_STAIRS_S && i == 0)
                    nf = cf - 1;
                else if (tileBelowTarget == Stage::TILE_STAIRS_E && i == 3)
                    nf = cf - 1;
                else if (tileBelowTarget == Stage::TILE_STAIRS_W && i == 1)
                    nf = cf - 1;
            }
            else
            {
                if (stage->IsWallForEnemy(cf, cx, ny) || stage->IsWallForEnemy(cf, nx, cy))
                    continue;
            }

            int nextTile = stage->GetTile(nf, nx, ny);
            bool isNextStairs = (nextTile >= Stage::TILE_STAIRS_N && nextTile <= Stage::TILE_STAIRS_W);
            if (isNextStairs && i >= 4)
                continue;

            if (!stage->IsWallForEnemy(nf, nx, ny))
            {
                neighbors.push_back({nf, nx, ny});
            }
        }

        for (auto& n : neighbors)
        {
            int nf = std::get<0>(n), nx = std::get<1>(n), ny = std::get<2>(n);
            int neighbor = GetIndex(nf, nx, ny);
            float tentative_g = gScore[current] + 1.0f;

            if (gScore.find(neighbor) == gScore.end() || tentative_g < gScore[neighbor])
            {
                cameFrom[neighbor] = current;
                gScore[neighbor] = tentative_g;
                float h =
                    static_cast<float>(std::max(std::abs(nx - goalX), std::abs(ny - goalY)) + std::abs(nf - goalF) * 2);
                openSet.push({tentative_g + h, neighbor});
            }
        }
    }
    return path;
}

/**
 * @brief プレイヤーがエネミーの視界範囲・視野角内、または近接円内に存在するか判定します。
 */
bool Enemy::CanSeePlayer(const Player* player, const Stage* stage) const
{
    if (!player)
        return false;

    if (stage->GetFloorIndex(m_position.y) != stage->GetFloorIndex(player->GetPosition().y))
        return false;

    DirectX::XMFLOAT3 pPos = player->GetPosition();
    float dx = pPos.x - m_position.x, dy = pPos.y - m_position.y, dz = pPos.z - m_position.z;
    float distSq = dx * dx + dy * dy + dz * dz;

    float effectiveSightRange = (m_state == EnemyState::Chase) ? (SIGHT_RANGE * 2.0f) : SIGHT_RANGE;

    if (distSq > effectiveSightRange * effectiveSightRange)
        return false;

    float dist = sqrt(distSq);

    constexpr float PROXIMITY_RADIUS = 0.5f * 4.0f;
    if (distSq <= PROXIMITY_RADIUS * PROXIMITY_RADIUS)
    {
        DirectX::XMFLOAT3 eyePos = DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z);
        DirectX::XMFLOAT3 targetPos = player->GetCamera()->GetPosition();

        if (!stage->RayCastWall(eyePos, targetPos))
            return true;
    }

    if (dist == 0.0f)
    {
        DirectX::XMFLOAT3 eyePos = DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z);
        DirectX::XMFLOAT3 targetPos = player->GetCamera()->GetPosition();
        return !stage->RayCastWall(eyePos, targetPos);
    }

    float dirX = dx / dist, dirZ = dz / dist;
    float forwardX = sin(m_yaw), forwardZ = cos(m_yaw);
    float dotProduct = (dirX * forwardX) + (dirZ * forwardZ);
    float halfAngleRad = DirectX::XMConvertToRadians(SIGHT_ANGLE * 0.5f);
    float threshold = cos(halfAngleRad);

    if (dotProduct >= threshold)
    {
        DirectX::XMFLOAT3 eyePos = DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z);
        DirectX::XMFLOAT3 targetPos = player->GetCamera()->GetPosition();

        if (stage->RayCastWall(eyePos, targetPos))
            return false;
        return true;
    }
    return false;
}

/**
 * @brief 目標座標に向かって移動し、壁や床との当たり判定を行います。
 */
void Enemy::MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage)
{
    auto* collider = GetComponent<SphereColliderComponent>();

    float dx = targetPos.x - m_position.x;
    float dz = targetPos.z - m_position.z;
    float dist = sqrt(dx * dx + dz * dz);

    if (dist > 0.0f)
    {
        m_yaw = atan2(dx, dz);
        float moveX = (dx / dist) * speed * dt;
        float moveZ = (dz / dist) * speed * dt;

        DirectX::XMFLOAT3 oldPos = m_position;

        m_position.x += moveX;
        if (collider && collider->enabled)
        {
            auto sphereX = collider->GetWorldSphere(m_position);
            if (stage->CheckWallCollision(sphereX))
                m_position.x -= moveX;
        }

        m_position.z += moveZ;
        if (collider && collider->enabled)
        {
            auto sphereZ = collider->GetWorldSphere(m_position);
            if (stage->CheckWallCollision(sphereZ))
                m_position.z -= moveZ;
        }

        float movedDistSq = (m_position.x - oldPos.x) * (m_position.x - oldPos.x) +
                            (m_position.z - oldPos.z) * (m_position.z - oldPos.z);

        if (movedDistSq < 0.0001f && speed > 0.0f)
        {
            m_position = oldPos;

            if (m_stuckTimer <= 0.0f)
            {
                m_currentPath.clear();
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

    m_velocityY -= GRAVITY * dt;
    m_position.y += m_velocityY * dt;

    if (collider && collider->enabled)
    {
        auto sphereY = collider->GetWorldSphere(m_position);
        float groundY = 0.0f;

        if (stage->CheckFloorCollision(sphereY, groundY))
        {
            if (m_position.y < groundY)
            {
                m_position.y = groundY;
                m_velocityY = 0.0f;
            }
        }
    }
}