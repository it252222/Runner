#include "pch.h"
#include "Enemy.h"
#include <cmath>
#include <algorithm> // reverse用

using namespace DirectX;

Enemy::Enemy()
    : m_state(EnemyState::Patrol), m_position(0, 0, 0), m_velocityY(0.0f), m_yaw(0.0f), m_patrolSpeed(2.0f),
      m_chaseSpeed(4.5f), m_radius(0.6f), m_currentCheckpointIndex(0), m_lookTimer(0.0f), m_baseYaw(0.0f),
      m_loseTimer(0.0f), m_sightRange(15.0f), m_sightAngle(90.0f)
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

    m_shape = DirectX::GeometricPrimitive::CreateBox(deviceContext, DirectX::XMFLOAT3(1.2f, 1.2f, 1.2f));
    m_effect = std::make_unique<DirectX::BasicEffect>(device);
    m_effect->SetLightingEnabled(true);
    m_effect->EnableDefaultLighting();
    m_effect->SetDiffuseColor(DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 1.0f));

    void const* shaderByteCode;
    size_t byteCodeLength;
    m_effect->GetVertexShaderBytecode(&shaderByteCode, &byteCodeLength);
    device->CreateInputLayout(DirectX::GeometricPrimitive::VertexType::InputElements,
                              DirectX::GeometricPrimitive::VertexType::InputElementCount, shaderByteCode,
                              byteCodeLength, m_inputLayout.GetAddressOf());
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
        return path; // 目的地が壁なら諦める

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
                float h = std::abs(nx - goalX) + std::abs(ny - goalY); // マンハッタン距離
                openSet.push({tentative_g + h, neighbor});
            }
        }
    }
    return path;
}

void Enemy::Update(GameContext& context, const Stage* stage, const Player* player)
{
    float dt = float(context.timer.GetElapsedSeconds());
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

            // 経路が空ならA*で再計算
            if (m_currentPath.empty())
            {
                m_currentPath = CalculatePath(m_position, m_checkpoints[m_currentCheckpointIndex], stage);

                if (m_currentPath.empty())
                {
                    // =========================================================
                    // ★修正：経路が見つからない（壁の中など）場合は、
                    // キョロキョロせずに「このポイントは無理だ」と諦めて次へスキップする
                    // =========================================================
                    m_currentCheckpointIndex = (m_currentCheckpointIndex + 1) % m_checkpoints.size();
                    break;
                }
            }

            // ルートに沿って歩く
            DirectX::XMFLOAT3 targetPos = m_currentPath.front();
            float dx = targetPos.x - m_position.x;
            float dz = targetPos.z - m_position.z;

            if (sqrt(dx * dx + dz * dz) < 0.5f)
            {
                m_currentPath.erase(m_currentPath.begin()); // 到着したら次のポイントへ
                if (m_currentPath.empty())
                {
                    // 最終地点（チェックポイント）に着いた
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
                m_currentPath.clear(); // 次のポイント用に経路をリセット
            }
            break;
        }

        case EnemyState::Chase:
        {
            if (canSee)
            {
                m_currentPath.clear(); // 見えている間は経路探索をリセットし直線で追う
                MoveTowards(player->GetPosition(), m_chaseSpeed, dt, stage);
            }
            else
            {
                m_loseTimer += dt;

                // ★見失った場所まで「A*で壁を避けて」向かう！
                if (m_currentPath.empty())
                {
                    m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                }

                if (!m_currentPath.empty())
                {
                    XMFLOAT3 targetPos = m_currentPath.front();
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
}

// ---------------------------------------------------------
// (CanSeePlayer, MoveTowards, Render は前回のコードをそのまま維持)
// ---------------------------------------------------------
bool Enemy::CanSeePlayer(const Player* player, const Stage* stage) const
{
    if (!player)
        return false;
    DirectX::XMFLOAT3 pPos = player->GetPosition();
    float dx = pPos.x - m_position.x;
    float dy = pPos.y - m_position.y;
    float dz = pPos.z - m_position.z;
    float distSq = dx * dx + dy * dy + dz * dz;
    if (distSq > m_sightRange * m_sightRange)
        return false;
    float dist = sqrt(distSq);
    if (dist == 0.0f)
        return true;
    float dirX = dx / dist;
    float dirZ = dz / dist;
    float forwardX = sin(m_yaw);
    float forwardZ = cos(m_yaw);
    float dotProduct = (dirX * forwardX) + (dirZ * forwardZ);
    float halfAngleRad = DirectX::XMConvertToRadians(m_sightAngle * 0.5f);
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
    m_currentPath.clear(); // 経路をクリアして、A*にルートを再構築させる！
}

void Enemy::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    if (m_shape && m_effect)
    {
        m_effect->SetDiffuseColor(DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 1.0f));
        DirectX::XMMATRIX world = DirectX::XMMatrixRotationY(m_yaw) *
                                  DirectX::XMMatrixTranslation(m_position.x, m_position.y + m_radius, m_position.z);
        m_effect->SetWorld(world);
        m_effect->SetView(view);
        m_effect->SetProjection(proj);
        m_shape->Draw(m_effect.get(), m_inputLayout.Get());

        m_effect->SetDiffuseColor(DirectX::XMVectorSet(1.0f, 1.0f, 0.0f, 1.0f));
        float halfAngle = DirectX::XMConvertToRadians(m_sightAngle * 0.5f);
        float leftAngle = m_yaw - halfAngle;
        float rightAngle = m_yaw + halfAngle;

        for (float d = 2.0f; d <= m_sightRange; d += 2.0f)
        {
            DirectX::XMFLOAT3 leftPos = {m_position.x + sin(leftAngle) * d, m_position.y + 0.5f,
                                         m_position.z + cos(leftAngle) * d};
            DirectX::XMMATRIX leftWorld = DirectX::XMMatrixScaling(0.15f, 0.15f, 0.15f) *
                                          DirectX::XMMatrixTranslation(leftPos.x, leftPos.y, leftPos.z);
            m_effect->SetWorld(leftWorld);
            m_shape->Draw(m_effect.get(), m_inputLayout.Get());

            DirectX::XMFLOAT3 rightPos = {m_position.x + sin(rightAngle) * d, m_position.y + 0.5f,
                                          m_position.z + cos(rightAngle) * d};
            DirectX::XMMATRIX rightWorld = DirectX::XMMatrixScaling(0.15f, 0.15f, 0.15f) *
                                           DirectX::XMMatrixTranslation(rightPos.x, rightPos.y, rightPos.z);
            m_effect->SetWorld(rightWorld);
            m_shape->Draw(m_effect.get(), m_inputLayout.Get());
        }
        for (float a = leftAngle; a <= rightAngle; a += 0.2f)
        {
            DirectX::XMFLOAT3 arcPos = {m_position.x + sin(a) * m_sightRange, m_position.y + 0.5f,
                                        m_position.z + cos(a) * m_sightRange};
            DirectX::XMMATRIX arcWorld = DirectX::XMMatrixScaling(0.15f, 0.15f, 0.15f) *
                                         DirectX::XMMatrixTranslation(arcPos.x, arcPos.y, arcPos.z);
            m_effect->SetWorld(arcWorld);
            m_shape->Draw(m_effect.get(), m_inputLayout.Get());
        }
    }
}