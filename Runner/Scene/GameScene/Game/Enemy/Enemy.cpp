#include "pch.h"
#include "Enemy.h"
#include <cmath>
#include <algorithm>

using namespace DirectX;

/**
 * @brief Enemyクラスのコンストラクタ。AIステートや移動速度の初期化を行う
 */
Enemy::Enemy()
    : m_state(EnemyState::Patrol)
    , m_position(0, 0, 0)
    , m_velocityY(0.0f)
    , m_yaw(0.0f)
    , m_patrolSpeed(2.0f)
    , m_chaseSpeed(4.5f)
    , m_radius(0.6f)
    , m_currentCheckpointIndex(0)
    , m_lookTimer(0.0f)
    , m_baseYaw(0.0f)
    , m_loseTimer(0.0f)
{
}

/**
 * @brief 敵キャラクターの初期配置と、アニメーターの初期化を行う
 * 
 * @param context ゲーム全体の共有データ
 * @param startPos 敵の初期配置座標
 */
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

/**
 * @brief 敵のAIの状態と位置を更新します。
 * 
 * @param context コンテキスト
 * @param stage ステージ情報
 * @param player プレイヤー情報
 */
void Enemy::Update(GameContext& context, const Stage* stage, const Player* player)
{
    float dt = float(context.timer.GetElapsedSeconds());

    // プレイヤーが持つ松明の光源情報を取得し、自身のシェーダーに渡す準備をする
    if (player && player->GetTorch())
    {
        m_torchPos = player->GetTorch()->GetPosition();
        m_torchColor = player->GetTorch()->GetColor();
        m_torchRange = player->GetTorch()->GetRange();
    }

    // プレイヤーが死亡演出中（ジャンプスケア中）の場合は追従を止め、アニメーションをTポーズで固定する
    if (player && player->GetIsDying())
    {
        m_animator.Update(dt, true);
        return;
    }

    // プレイヤーを視認できた場合、強制的に追跡ステートに移行し、最後に見た位置を記憶する
    bool canSee = CanSeePlayer(player, stage);
    if (canSee)
    {
        m_state = EnemyState::Chase;
        m_loseTimer = 0.0f;
        m_lastKnownPlayerPos = player->GetPosition();
    }

    // 現在のAIのステートに基づく行動処理
    switch (m_state)
    {
        case EnemyState::Patrol:
        {
            if (m_checkpoints.empty())
                break;

            // 経路が未設定の場合、現在の目的地へのA*経路を計算する
            if (m_currentPath.empty())
            {
                m_currentPath = CalculatePath(m_position, m_checkpoints[m_currentCheckpointIndex], stage);

                // 経路が見つからなければ、目的地を諦めて次のチェックポイントへ移行する
                if (m_currentPath.empty())
                {
                    m_currentCheckpointIndex = (m_currentCheckpointIndex + 1) % m_checkpoints.size();
                    break;
                }
            }

            DirectX::XMFLOAT3 targetPos = m_currentPath.front();
            float dx = targetPos.x - m_position.x;
            float dz = targetPos.z - m_position.z;

            // 経路上の次のノードに到着した場合、ノードを破棄して次の地点を目指す
            if (sqrt(dx * dx + dz * dz) < REACH_DISTANCE)
            {
                m_currentPath.erase(m_currentPath.begin());

                // 全ての経路を歩き終わった場合、周囲を見回すステートへ移行する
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
            // 時間経過に伴い、サイン波を利用して首を左右に振る動きを作る
            m_lookTimer += dt;
            m_yaw = m_baseYaw + sin(m_lookTimer * 2.0f) * 0.8f;

            // 規定時間見回し終わったら、次のチェックポイントを目指す巡回ステートへ戻る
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
            // 視界に捉え続けている間は、直接プレイヤーの現在位置に向かって最短距離で進む
            if (canSee)
            {
                m_currentPath.clear();
                MoveTowards(player->GetPosition(), m_chaseSpeed, dt, stage);
            }
            else
            {
                // 見失った場合は、最後に目視した座標への経路を計算してそこへ向かう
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

                    if (sqrt(dx * dx + dz * dz) < REACH_DISTANCE)
                    {
                        m_currentPath.erase(m_currentPath.begin());
                    }
                    else
                    {
                        MoveTowards(targetPos, m_chaseSpeed, dt, stage);
                    }
                }

                // 一定時間見失った状態が続いた場合、追跡を諦めて最も近い巡回ルートへ復帰する
                if (m_loseTimer > LOSE_TARGET_TIME)
                {
                    FindNearestCheckpoint(stage);
                    m_state = EnemyState::Patrol;
                }
            }
            break;
        }
    }

    // 通常時はアニメーションを進行させる
    m_animator.Update(dt, false);
}

/**
 * @brief 敵の3Dモデルと、視界を表す円錐を描画する
 * 
 * @param context ゲーム全体の共有データ
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void Enemy::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    m_animator.Render(deviceContext, context.commonStates, view, proj, m_position, m_yaw, m_torchPos, m_torchColor,
                      m_torchRange);
}

/**
 * @brief 敵が巡回するチェックポイントのリストを設定する
 * 
 * @param points 巡回ルートとなるワールド座標の配列
 */
void Enemy::SetCheckpoints(const std::vector<DirectX::XMFLOAT3>& points)
{
    m_checkpoints = points;
    m_currentCheckpointIndex = 0;
}

/**
 * @brief A*アルゴリズムを用いて、指定した目的地までの最短経路を計算します
 * 
 * @param start 探索の開始座標
 * @param goal 探索の目標座標
 * @param stage グリッド情報を持つステージ情報
 * 
 * @return 目的地に到達するためのワールド座標のリスト。到達不可能な場合は空のリストを返す
 */
std::vector<DirectX::XMFLOAT3> Enemy::CalculatePath(DirectX::XMFLOAT3 start, DirectX::XMFLOAT3 goal, const Stage* stage)
{
    std::vector<DirectX::XMFLOAT3> path;
    int startX, startY, goalX, goalY;

    // ワールド座標をグリッド配列のインデックスに変換する
    stage->WorldToGrid(start, startX, startY);
    stage->WorldToGrid(goal, goalX, goalY);

    // 目的地が壁の中であれば経路探索を行わずに終了する
    if (stage->IsWall(goalX, goalY))
        return path;

    int width = stage->GetWidth();
    auto GetIndex = [width](int x, int y) { return y * width + x; };

    int startIndex = GetIndex(startX, startY);
    int goalIndex = GetIndex(goalX, goalY);

    // スタートとゴールが同じマスの場合は移動不要としてゴール地点のみを返す
    if (startIndex == goalIndex)
    {
        path.push_back(goal);
        return path;
    }

    // A*探索用のデータ構造
    std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<std::pair<float, int>>>
        openSet;
    std::unordered_map<int, int> cameFrom;
    std::unordered_map<int, float> gScore;

    gScore[startIndex] = 0.0f;
    openSet.push({0.0f, startIndex});

    // 探索方向
    int dx[] = {0, 1, 0, -1};
    int dy[] = {-1, 0, 1, 0};

    while (!openSet.empty())
    {
        // 推定総コストが最も低いノードを取り出す
        int current = openSet.top().second;
        openSet.pop();

        // 目標地点に到達した場合、親ノードを遡って経路を構築する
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
            // ゴールからスタートへ逆順に積まれているため、正順に並べ直す
            std::reverse(path.begin(), path.end());
            return path;
        }

        int cx = current % width;
        int cy = current / width;

        // 隣接する4マスのコストを評価する
        for (int i = 0; i < 4; ++i)
        {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (stage->IsWall(nx, ny))
                continue;

            int neighbor = GetIndex(nx, ny);

            // 隣接ノードへの実際の移動コスト
            float tentative_g = gScore[current] + 1.0f;

            // 未探索、またはより低コストなルートが見つかった場合に情報を更新する
            if (gScore.find(neighbor) == gScore.end() || tentative_g < gScore[neighbor])
            {
                cameFrom[neighbor] = current;
                gScore[neighbor] = tentative_g;

                // マンハッタン距離によるヒューリスティックコスト（推定残り距離）の計算
                float h = static_cast<float>(std::abs(nx - goalX) + std::abs(ny - goalY));

                // 実コストと推定コストの合計値を優先度としてキューに追加する
                openSet.push({tentative_g + h, neighbor});
            }
        }
    }
    return path;
}

/**
 * @brief プレイヤーが敵の視界内にいるか判定する
 * 
 * @param player 判定対象となるプレイヤー
 * @param stage 壁による視界の遮断を計算するためのステージ情報
 * 
 * @return 視界内にプレイヤーがおり、かつ間に障害物がなければ true を返します。
 */
bool Enemy::CanSeePlayer(const Player* player, const Stage* stage) const
{
    if (!player)
        return false;

    DirectX::XMFLOAT3 pPos = player->GetPosition();
    float dx = pPos.x - m_position.x;
    float dy = pPos.y - m_position.y;
    float dz = pPos.z - m_position.z;
    float distSq = dx * dx + dy * dy + dz * dz;

    // 定義された視界距離よりも遠ければ見えないものとする
    if (distSq > SIGHT_RANGE * SIGHT_RANGE)
        return false;

    float dist = sqrt(distSq);
    if (dist == 0.0f)
        return true;

    // プレイヤーへの方向ベクトルと、自身の向いている方向ベクトルの内積を計算する
    float dirX = dx / dist;
    float dirZ = dz / dist;
    float forwardX = sin(m_yaw);
    float forwardZ = cos(m_yaw);
    float dotProduct = (dirX * forwardX) + (dirZ * forwardZ);

    // 視界の角度を制限するためのしきい値を計算する
    float halfAngleRad = DirectX::XMConvertToRadians(SIGHT_ANGLE * 0.5f);
    float threshold = cos(halfAngleRad);

    // プレイヤーが視界角の扇形の中に収まっているか判定する
    if (dotProduct >= threshold)
    {
        // レイキャストを用いて、敵の目線からプレイヤーのカメラ位置の間に壁がないかを調べる
        DirectX::XMFLOAT3 eyePos = DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z);
        DirectX::XMFLOAT3 targetPos = player->GetCameraPosition();
        if (stage->RayCastWall(eyePos, targetPos))
            return false;

        return true;
    }
    return false;
}

/**
 * @brief 指定した目標座標に向かって移動し、壁や床との当たり判定を処理する
 * 
 * @param targetPos 移動目標
 * @param speed 移動速度
 * @param dt 前フレームからの経過時間
 * @param stage ステージ情報
 */
void Enemy::MoveTowards(DirectX::XMFLOAT3 targetPos, float speed, float dt, const Stage* stage)
{
    float dx = targetPos.x - m_position.x;
    float dz = targetPos.z - m_position.z;
    float dist = sqrt(dx * dx + dz * dz);

    if (dist > 0.0f)
    {
        // ターゲットの方向を向く
        m_yaw = atan2(dx, dz);
        float moveX = (dx / dist) * speed * dt;
        float moveZ = (dz / dist) * speed * dt;

        // X軸方向の移動と壁のめり込み防止処理
        m_position.x += moveX;
        DirectX::BoundingSphere sphereX(DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z),
                                        m_radius);
        if (stage->CheckWallCollision(sphereX))
            m_position.x -= moveX;

        // Z軸方向の移動と壁のめり込み防止処理
        m_position.z += moveZ;
        DirectX::BoundingSphere sphereZ(DirectX::XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z),
                                        m_radius);
        if (stage->CheckWallCollision(sphereZ))
            m_position.z -= moveZ;
    }

    // 重力の適用と床との当たり判定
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

/**
 * @brief 現在位置から最も近いチェックポイントを検索し、次の目標地点として設定する
 * 
 * @param stage 経路探索に使用するステージ情報
 */
void Enemy::FindNearestCheckpoint(const Stage* stage)
{
    if (m_checkpoints.empty())
        return;

    float minDistSq = FLT_MAX;
    int nearestIdx = 0;

    // すべてのチェックポイントとの距離を比較して最短のものを探す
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