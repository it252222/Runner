#include "pch.h"
#include "Enemy.h"
#include <cmath>
#include <algorithm>

using namespace DirectX;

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

    // ★描画系の初期化はアニメーターに委譲する
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    m_animator.Initialize(device, deviceContext, SIGHT_RANGE, SIGHT_ANGLE);
}

void Enemy::SetCheckpoints(const std::vector<XMFLOAT3>& points)
{
    m_checkpoints = points;
    m_currentCheckpointIndex = 0;
}

std::vector<DirectX::XMFLOAT3> Enemy::CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage)
{
    std::vector<DirectX::XMFLOAT3> path;
    int startX, startY, goalX, goalY;

    stage->WorldToGrid(start, startX, startY);
    stage->WorldToGrid(goal, goalX, goalY);

    if (stage->IsWall(goalX, goalY))
        return path;

    int width = stage->GetWidth();
    auto GetIndex = [width](int x, int y) { return y * width + x; };

    int startIndex = GetIndex(startX, startY);
    int goalIndex = GetIndex(goalX, goalY);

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

    int dx[] = {0, 1, 0, -1};
    int dy[] = {-1, 0, 1, 0};
    while (!openSet.empty())
    {
        int current = openSet.top().second;
        openSet.pop();

        if (current == goalIndex)
        {
            int curr = goalIndex;
            while (curr != startIndex)
            {
                int cx = curr % width;
                int cy = curr / width;
                path.push_back(stage->GridToWorld(cx, cy));
                curr = cameFrom[curr];
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        int cx = current % width;
        int cy = current / width;

        for (int i = 0; i < 4; ++i)
        {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (stage->IsWall(nx, ny))
                continue;

            int neighbor = GetIndex(nx, ny);
            float tentative_g = gScore[current] + 1.0f;

            if (gScore.find(neighbor) == gScore.end() || tentative_g < gScore[neighbor])
            {
                cameFrom[neighbor] = current;
                gScore[neighbor] = tentative_g;
                float h = static_cast<float>(std::abs(nx - goalX) + std::abs(ny - goalY));
                openSet.push({tentative_g + h, neighbor});
            }
        }
    }
    return path;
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

    bool canSee = CanSeePlayer(player, stage);
    if (canSee)
    {
        m_state = EnemyState::Chase;
        m_loseTimer = 0.0f;
        m_lastKnownPlayerPos = player->GetPosition();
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
            if (sqrt(dx * dx + dz * dz) < 0.5f)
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
            if (m_lookTimer > 3.0f)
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
                m_currentPath.clear();
                MoveTowards(player->GetPosition(), m_chaseSpeed, dt, stage);
            }
            else
            {
                m_loseTimer += dt;
                if (m_currentPath.empty())
                {
                    m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                }
                if (!m_currentPath.empty())
                {
                    DirectX::XMFLOAT3 targetPos = m_currentPath.front();
                    float dx = targetPos.x - m_position.x;
                    float dz = targetPos.z - m_position.z;
                    if (sqrt(dx * dx + dz * dz) < 0.5f)
                    {
                        m_currentPath.erase(m_currentPath.begin());
                    }
                    else
                    {
                        MoveTowards(targetPos, m_chaseSpeed, dt, stage);
                    }
                }
                if (m_loseTimer > 3.0f)
                {
                    FindNearestCheckpoint(stage);
                    m_state = EnemyState::Patrol;
                }
            }
            break;
        }
    }

    // ★最後にアニメーションの時間を進める
    m_animator.Update(dt);
}

bool Enemy::CanSeePlayer(const Player* player, const Stage* stage) const
{
    if (!player)
        return false;
    DirectX::XMFLOAT3 pPos = player->GetPosition();
    float dx = pPos.x - m_position.x;
    float dy = pPos.y - m_position.y;
    float dz = pPos.z - m_position.z;
    float distSq = dx * dx + dy * dy + dz * dz;
    if (distSq > SIGHT_RANGE * SIGHT_RANGE)
        return false;
    float dist = sqrt(distSq);
    if (dist == 0.0f)
        return true;

    float dirX = dx / dist;
    float dirZ = dz / dist;
    float forwardX = sin(m_yaw);
    float forwardZ = cos(m_yaw);
    float dotProduct = (dirX * forwardX) + (dirZ * forwardZ);
    float halfAngleRad = DirectX::XMConvertToRadians(SIGHT_ANGLE * 0.5f);
    float threshold = cos(halfAngleRad);

    if (dotProduct >= threshold)
    {
        DirectX::XMFLOAT3 eyePos = DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z);
        DirectX::XMFLOAT3 targetPos = player->GetCameraPosition();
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
    m_velocityY -= 15.0f * dt;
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
    if (m_checkpoints.empty())
        return;
    float minDistSq = FLT_MAX;
    int nearestIdx = 0;
    for (int i = 0; i < m_checkpoints.size(); ++i)
    {
        float dx = m_checkpoints[i].x - m_position.x;
        float dz = m_checkpoints[i].z - m_position.z;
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

void Enemy::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    m_animator.Render(deviceContext, context.commonStates, view, proj, m_position, m_yaw, m_torchPos, m_torchColor,
                      m_torchRange);
}