#include "pch.h"
#include "Enemy.h"
#include <cmath>
#include <algorithm>
#include <tuple>
#include "../../../../AudioManager.h"
#include <cstdlib>
#include "Engine/Component/SphereColliderComponent.h" // ★追加: パスは実際の階層に合わせてください

using namespace DirectX;

/**
 * @brief Enemyクラスのコンストラクタ。AIステートや移動速度などの初期化を行います。
 */
Enemy::Enemy()
    : m_state(EnemyState::Patrol), m_position(0, 0, 0), m_velocityY(0.0f), m_yaw(0.0f), m_patrolSpeed(2.0f),
      m_chaseSpeed(4.5f), m_radius(0.4f), m_lookTimer(0.0f), m_baseYaw(0.0f), m_lastKnownPlayerPos(0.0f, 0.0f, 0.0f),
      m_loseTimer(0.0f), m_repathTimer(0.0f), m_patrolTarget(0, 0, 0), m_hasPatrolTarget(false)
{
    // デフォルトの球コライダーをコンポーネントとしてアタッチしておく
    auto* col = AddComponent<SphereColliderComponent>();
    col->offset = DirectX::XMFLOAT3(0.0f, m_radius, 0.0f);
    col->radius = m_radius;
}

/**
 * @brief エネミーの初期座標を設定し、アニメーターなど内部コンポーネントを初期化します。
 * @param context ゲーム全体の共有データ
 * @param startPos エネミーのスポーン座標
 */
void Enemy::Initialize(GameContext& context, XMFLOAT3 startPos)
{
    m_position = startPos;
    m_state = EnemyState::Patrol;
    m_velocityY = 0.0f;
    m_currentPath.clear();
    m_hasPatrolTarget = false;

    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // アニメーターの初期化
    m_animator.Initialize(device, deviceContext, SIGHT_RANGE, SIGHT_ANGLE);
    m_debugSphere = DirectX::GeometricPrimitive::CreateSphere(context.deviceResources.GetD3DDeviceContext(), 1.0f, 8);
}

/**
 * @brief マップ内からランダムな歩行可能マスを選び、巡回の目的地に設定します。
 * @param stage マップステージ情報
 */
void Enemy::ChooseRandomPatrolTarget(const Stage* stage)
{
    if (!stage)
        return;

    int floorIdx = stage->GetFloorIndex(m_position.y);
    int width = stage->GetWidth();
    int height = stage->GetHeight();

    if (width <= 0 || height <= 0)
        return;

    int currentX, currentY;
    stage->WorldToGrid(m_position, currentX, currentY);

    const int MAX_ATTEMPTS = 20;

    // MAX_ATTEMPTS内の現在地から離れた場所を探す
    for (int i = 0; i < MAX_ATTEMPTS; ++i)
    {
        int rx = rand() % width;
        int ry = rand() % height;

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

    // 離れた場所が見つからなかった場合は、近場でも良いので壁でない場所を探す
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
 * @brief エネミーのAI（巡回、索敵、追跡）の更新、移動処理、およびアニメーションの更新を行います。
 * @param context ゲーム全体の共有データ
 * @param stage 現在のマップステージ情報（当たり判定や経路探索に使用）
 * @param player プレイヤー情報（視界判定や追跡ターゲットとして使用）
 */
void Enemy::Update(GameContext& context, const Stage* stage, const Player* player)
{
    float dt = float(context.timer.GetElapsedSeconds());

    // プレイヤーの松明情報を取得
    if (player && player->GetTorch())
    {
        m_torchPos = player->GetTorch()->GetPosition();
        m_torchColor = player->GetTorch()->GetColor();
        m_torchRange = player->GetTorch()->GetRange();
    }

    // プレイヤー死亡時は専用のアニメーション更新のみ行う
    if (player && player->GetIsDying())
    {
        m_animator.Update(dt, true);
        return;
    }

    // 視界判定
    bool canSee = CanSeePlayer(player, stage);
    if (canSee && m_state != EnemyState::Chase)
    {
        m_state = EnemyState::Chase;
        m_loseTimer = 0.0f;
        m_lastKnownPlayerPos = player->GetPosition();
        m_currentPath.clear();
        m_repathTimer = 0.0f;
        m_hasPatrolTarget = false;
    }

    switch (m_state)
    {
        case EnemyState::Patrol:
        {
            AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/GameBGM.wav", 0.5f);

            if (!m_hasPatrolTarget)
            {
                ChooseRandomPatrolTarget(stage);
            }

            if (m_hasPatrolTarget && m_currentPath.empty())
            {
                m_currentPath = CalculatePath(m_position, m_patrolTarget, stage);
                if (m_currentPath.empty())
                {
                    m_hasPatrolTarget = false;
                    break;
                }
            }

            if (!m_currentPath.empty())
            {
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
            AudioManager::GetInstance().PlayBGM(L"Resources/Sounds/Chase.wav", 0.5f);
            m_repathTimer -= dt;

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

                if (m_repathTimer <= 0.0f)
                {
                    if (m_currentPath.empty() || currentGoalX != newGoalX || currentGoalY != newGoalY)
                    {
                        m_lastKnownPlayerPos = player->GetPosition();
                        m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                        m_repathTimer = 0.5f;
                    }
                }
                else
                {
                    m_lastKnownPlayerPos = player->GetPosition();
                }
            }
            else
            {
                m_loseTimer += dt;
                if (m_currentPath.empty() && m_repathTimer <= 0.0f)
                {
                    m_currentPath = CalculatePath(m_position, m_lastKnownPlayerPos, stage);
                    m_repathTimer = 0.5f;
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
                m_state = EnemyState::Patrol;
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
 * @param context ゲーム全体の共有データ
 * @param view ビュー行列
 * @param proj プロジェクション行列
 * @param showHitboxes 当たり判定を描画するかどうかのフラグ
 */
void Enemy::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, bool showHitboxes)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    m_animator.Render(deviceContext, context.commonStates, view, proj, m_position, m_yaw, m_torchPos, m_torchColor,
                      m_torchRange);

    //　コンポーネントが持つ情報を使ってデバッグ球を描画する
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
 * @brief A*アルゴリズムを用いて、斜め移動（8方向）と階層移動を含めた柔軟な3D経路探索を行います。
 * @param start 探索の開始座標
 * @param goal 探索の目標座標
 * @param stage マップステージ情報
 * @return 目的地までのワールド座標のリスト（パスが見つからない場合は空のリスト）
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
 * @brief プレイヤーがエネミーの視界範囲および視野角内に存在し、かつ遮蔽物がないかを判定します。
 * @param player プレイヤー情報
 * @param stage マップステージ情報（レイキャスト用）
 * @return プレイヤーを視認できている場合は true を返します。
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

/**
 * @brief 目標座標に向かって移動し、壁や床との当たり判定を行います。
 * @param targetPos 目標となるワールド座標
 * @param speed 移動速度
 * @param dt デルタタイム
 * @param stage マップステージ情報
 */
void Enemy::MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage)
{
    // 球コライダーコンポーネント経由で当たり判定を行う
    auto* collider = GetComponent<SphereColliderComponent>();

    float dx = targetPos.x - m_position.x;
    float dz = targetPos.z - m_position.z;
    float dist = sqrt(dx * dx + dz * dz);

    if (dist > 0.0f)
    {
        m_yaw = atan2(dx, dz);
        float moveX = (dx / dist) * speed * dt;
        float moveZ = (dz / dist) * speed * dt;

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