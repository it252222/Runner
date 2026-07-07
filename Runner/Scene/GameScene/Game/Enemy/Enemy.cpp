#include "pch.h"
#include "Enemy.h"
#include <cmath>
#include <algorithm>
#include <tuple>

using namespace DirectX;

/**
 * @brief Enemyクラスのコンストラクタ。AIステートや移動速度の初期化を行う
 */
Enemy::Enemy()
    : m_state(EnemyState::Patrol), m_position(0, 0, 0), m_velocityY(0.0f), m_yaw(0.0f), m_patrolSpeed(2.0f),
      m_chaseSpeed(4.5f), m_radius(0.6f), m_currentCheckpointIndex(0), m_lookTimer(0.0f), m_baseYaw(0.0f),
      m_loseTimer(0.0f)
{
}

void Enemy::Initialize(GameContext& context, XMFLOAT3 startPos)
{
    m_position = startPos;
    m_state = EnemyState::Patrol;
    m_velocityY = 0.0f;
    m_currentPath.clear();

    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    m_animator.Initialize(device, deviceContext, SIGHT_RANGE, SIGHT_ANGLE);
}

void Enemy::Update(GameContext& context, const Stage* stage, const Player* player)
{
    float dt = float(context.timer.GetElapsedSeconds());

    if (player && player->GetTorch())
    {
        m_torchPos = player->GetTorch()->GetPosition();
        m_torchColor = player->GetTorch()->GetColor();
        m_torchRange = player->GetTorch()->GetRange();
    }

    if (player && player->GetIsDying())
    {
        m_animator.Update(dt, true);
        return;
    }

    bool canSee = CanSeePlayer(player, stage);
    if (canSee && m_state != EnemyState::Chase)
    {
        m_state = EnemyState::Chase;
        m_loseTimer = 0.0f;
        m_lastKnownPlayerPos = player->GetPosition();
        m_currentPath.clear();
    }

    switch (m_state)
    {
        case EnemyState::Patrol:
        {
            if (m_checkpoints.empty())
                break;

            if (m_currentPath.empty())
            {
                m_currentPath = CalculatePath(m_position, m_checkpoints[m_currentCheckpointIndex], stage);
                if (m_currentPath.empty())
                {
                    m_currentCheckpointIndex = (m_currentCheckpointIndex + 1) % m_checkpoints.size();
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
                    m_state = EnemyState::LookAround;
                    m_lookTimer = 0.0f;
                    m_baseYaw = m_yaw;
                }
            }
            else
            {
                MoveTowards(targetPos, m_patrolSpeed, dt, stage);
            }
            break;
        }
        case EnemyState::LookAround:
        {
            m_lookTimer += dt;
            m_yaw = m_baseYaw + sin(m_lookTimer * 2.0f) * 0.8f;

            if (m_lookTimer > LOOK_AROUND_TIME)
            {
                m_currentCheckpointIndex = (m_currentCheckpointIndex + 1) % m_checkpoints.size();
                m_state = EnemyState::Patrol;
                m_currentPath.clear();
            }
            break;
        }
        case EnemyState::Chase:
        {
            if (canSee)
            {
                m_loseTimer = 0.0f;
                int currentGoalX = 0, currentGoalY = 0;
                int newGoalX = 0, newGoalY = 0;

                if (!m_currentPath.empty())
                {
                    stage->WorldToGrid(m_currentPath.back(), currentGoalX, currentGoalY);
                }
                stage->WorldToGrid(player->GetPosition(), newGoalX, newGoalY);

                if (m_currentPath.empty() || currentGoalX != newGoalX || currentGoalY != newGoalY)
                {
                    m_lastKnownPlayerPos = player->GetPosition();
                    m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                }
                else
                {
                    m_lastKnownPlayerPos = player->GetPosition();
                }
            }
            else
            {
                m_loseTimer += dt;
                if (m_currentPath.empty())
                {
                    m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                }
            }

            if (!m_currentPath.empty())
            {
                DirectX::XMFLOAT3 targetPos = m_currentPath.front();
                float dx = targetPos.x - m_position.x;
                float dz = targetPos.z - m_position.z;

                if (sqrt(dx * dx + dz * dz) < 1.5f)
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
                MoveTowards(m_lastKnownPlayerPos, m_chaseSpeed, dt, stage);
            }

            if (m_loseTimer > LOSE_TARGET_TIME)
            {
                FindNearestCheckpoint(stage);
                m_state = EnemyState::Patrol;
            }
            break;
        }
    }

    m_animator.Update(dt, false);
}

void Enemy::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    m_animator.Render(deviceContext, context.commonStates, view, proj, m_position, m_yaw, m_torchPos, m_torchColor,
                      m_torchRange);
}

void Enemy::SetCheckpoints(const std::vector<DirectX::XMFLOAT3>& points)
{
    m_checkpoints = points;
    m_currentCheckpointIndex = 0;
}

/**
 * @brief 斜め移動（8方向）と階層移動を含めた、柔軟な3D経路探索を行います。
 */
std::vector<DirectX::XMFLOAT3> Enemy::CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage)
{
    std::vector<DirectX::XMFLOAT3> path;
    int startX, startY, goalX, goalY;

    stage->WorldToGrid(start, startX, startY);
    stage->WorldToGrid(goal, goalX, goalY);

    int startF = stage->GetFloorIndex(start.y);
    int goalF = stage->GetFloorIndex(goal.y);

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

    // ★修正: 斜め移動を含めた8方向の探索配列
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

        for (int i = 0; i < 8; ++i)
        {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            int nf = cf;

            // 階段の処理は直進（0〜3番目）の時のみ適用する
            if (i < 4)
            {
                int currentTile = stage->GetTile(cf, cx, cy);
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
                // ★修正: 斜め移動時、壁にめり込みながら角を曲がらないようにする安全処理
                if (stage->IsWallForEnemy(cf, cx, ny) || stage->IsWallForEnemy(cf, nx, cy))
                {
                    continue;
                }
            }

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
                // 8方向移動のため、ヒューリスティック関数をマンハッタン距離からチェビシェフ距離へ変更
                float h =
                    static_cast<float>(std::max(std::abs(nx - goalX), std::abs(ny - goalY)) + std::abs(nf - goalF) * 2);
                openSet.push({tentative_g + h, neighbor});
            }
        }
    }
    return path;
}

bool Enemy::CanSeePlayer(const Player* player, const Stage* stage) const
{
    if (!player)
        return false;

    if (stage->GetFloorIndex(m_position.y) != stage->GetFloorIndex(player->GetPosition().y))
        return false;

    DirectX::XMFLOAT3 pPos = player->GetPosition();
    float dx = pPos.x - m_position.x, dy = pPos.y - m_position.y, dz = pPos.z - m_position.z;
    float distSq = dx * dx + dy * dy + dz * dz;

    if (distSq > SIGHT_RANGE * SIGHT_RANGE)
        return false;

    float dist = sqrt(distSq);
    if (dist == 0.0f)
        return true;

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

void Enemy::MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage)
{
    float dx = targetPos.x - m_position.x;
    float dz = targetPos.z - m_position.z;
    float dist = sqrt(dx * dx + dz * dz);

    if (dist > 0.0f)
    {
        m_yaw = atan2(dx, dz);
        float moveX = (dx / dist) * speed * dt;
        float moveZ = (dz / dist) * speed * dt;

        m_position.x += moveX;
        DirectX::BoundingSphere sphereX(DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z),
                                        m_radius);
        if (stage->CheckWallCollision(sphereX))
            m_position.x -= moveX;

        m_position.z += moveZ;
        DirectX::BoundingSphere sphereZ(DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z),
                                        m_radius);
        if (stage->CheckWallCollision(sphereZ))
            m_position.z -= moveZ;
    }

    m_velocityY -= GRAVITY * dt;
    m_position.y += m_velocityY * dt;
    DirectX::BoundingSphere sphereY(DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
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

void Enemy::FindNearestCheckpoint(const Stage* stage)
{
    (void)stage;
    if (m_checkpoints.empty())
        return;
    float minDistSq = FLT_MAX;
    int nearestIdx = 0;
    for (int i = 0; i < m_checkpoints.size(); ++i)
    {
        float dx = m_checkpoints[i].x - m_position.x, dz = m_checkpoints[i].z - m_position.z;
        float distSq = dx * dx + dz * dz;
        if (distSq < minDistSq)
        {
            minDistSq = distSq;
            nearestIdx = i;
        }
    }
    m_currentCheckpointIndex = nearestIdx;
    m_currentPath.clear();
}