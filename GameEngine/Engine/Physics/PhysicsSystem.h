#pragma once
#include "ICollisionSource.h"
#include "../Component/SphereColliderComponent.h"
#include "../Component/RigidBodyComponent.h"
#include <DirectXMath.h>
#include <algorithm>
#include <cmath>

class PhysicsSystem
{
public:
    /*
     * @brief リジッドボディとコライダーを使ってオブジェクトの移動と衝突解決を行う
     *
     * @param rigidBody 物理挙動コンポーネントのポインタ
     * @param collider コリジョンコンポーネントのポインタ
     * @param position 更新対象のオブジェクトのワールド座標
     * @param dt デルタタイム
     * @param collisionSource 当たり判定情報を提供するソース
     * @param outIsGrounded 接地しているかどうかのフラグを受け取るポインタ
     *
     * @return なし
     */
    static void ResolveMovement(RigidBodyComponent* rigidBody, SphereColliderComponent* collider,
                                DirectX::XMFLOAT3& position, float dt, const ICollisionSource* collisionSource,
                                bool* outIsGrounded = nullptr)
    {
        // 呼び出し元が接地フラグを求めている場合は、初期値としてfalseを設定しておく
        if (outIsGrounded)
            *outIsGrounded = false;

        // リジッドボディが存在しない、またはキネマティック設定の場合は処理をスキップ
        if (!rigidBody || rigidBody->isKinematic)
            return;

        // コライダーが有効で、当たり判定ソースが存在するかどうかをチェック
        bool hasCollider = collider && collider->enabled && collisionSource;

        // 重力を速度に積分し、現在の速度を更新する
        rigidBody->Integrate(dt);

        // 現在のX速度に基づいてX座標を移動させる
        float moveX = rigidBody->velocity.x * dt;
        if (moveX != 0.0f)
        {
            position.x += moveX;
            if (hasCollider)
            {
                // 移動後の位置でコライダーの球体をワールド空間に計算
                auto sphereX = collider->GetWorldSphere(position);

                // X軸方向に移動した結果、壁にめり込んでいるかどうかを判定
                if (collisionSource->CheckWallCollision(sphereX))
                {
                    // めり込んでいる場合はX軸の移動をキャンセルして元の位置に戻す
                    position.x -= moveX;
                    // 壁にぶつかったのでX方向の速度をゼロにする
                    rigidBody->velocity.x = 0.0f;
                }
            }
        }

        // 次に現在のZ速度に基づいてZ座標を移動させる
        float moveZ = rigidBody->velocity.z * dt;
        if (moveZ != 0.0f)
        {
            position.z += moveZ;
            if (hasCollider)
            {
                // 移動後の位置でコライダーの球体をワールド空間に計算
                auto sphereZ = collider->GetWorldSphere(position);

                // Z軸方向に移動した結果、壁にめり込んでいるかどうかを判定
                if (collisionSource->CheckWallCollision(sphereZ))
                {
                    // めり込んでいる場合はZ軸の移動をキャンセルして元の位置に戻す
                    position.z -= moveZ;
                    // 壁にぶつかったのでZ方向の速度をゼロにする
                    rigidBody->velocity.z = 0.0f;
                }
            }
        }

        // 最後に現在のY速度に基づいてY座標を移動させる
        position.y += rigidBody->velocity.y * dt;
        if (hasCollider)
        {
            // 移動後の位置でコライダーの球体をワールド空間に計算
            auto sphereY = collider->GetWorldSphere(position);
            // 床の高さを取得するための変数を準備
            float groundY = 0.0f;

            // 床と衝突しているか、および床のY座標を取得する
            if (collisionSource->CheckFloorCollision(sphereY, groundY))
            {
                // オブジェクトの現在のY座標がめり込んでいる場合
                if (position.y < groundY)
                {
                    // 位置を床の高さに押し戻す
                    position.y = groundY;
                    // 床にぶつかったので落下速度をゼロにする
                    rigidBody->velocity.y = 0.0f;

                    // 接地中は床との摩擦で横方向の速度を減衰させる
                    float damping = std::max(0.0f, 1.0f - rigidBody->drag * dt);
                    rigidBody->velocity.x *= damping;
                    rigidBody->velocity.z *= damping;

                    // 呼び出し元が接地フラグを求めている場合は、接地状態としてtrueを返す
                    if (outIsGrounded)
                        *outIsGrounded = true;
                }
            }
        }
    }

    /*
     * @brief 動的オブジェクト群との押し出し判定を行う
     *
     * @param position 判定対象オブジェクトのワールド座標
     * @param radius 判定対象オブジェクトの半径
     * @param height 判定対象オブジェクトの高さ
     * @param objects 動的オブジェクトのリスト
     *
     * @return なし
     */
    template <typename TBoxCollider, typename TItemComponent, typename TObjectList>
    static void ResolveDynamicCollisions(DirectX::XMFLOAT3& position, float radius, float height,
                                         const TObjectList& objects)
    {
        for (const auto& obj : objects)
        {
            if (!obj || obj->GetParent() != nullptr)
                continue;

            ResolveDynamicCollisionsRecursive<TBoxCollider, TItemComponent>(position, radius, height, obj.get());
        }
    }

private:
    template <typename TBoxCollider, typename TItemComponent, typename TObject>
    static void ResolveDynamicCollisionsRecursive(DirectX::XMFLOAT3& position, float radius, float height, TObject* obj)
    {
        if (!obj)
            return;

        // 物理的な押し出しが不要なオブジェクトはスキップ
        if (obj->template GetComponent<TItemComponent>() != nullptr)
            return;

        const auto worldMat = obj->GetWorldMatrix();

        for (auto& comp : obj->GetAllComponents())
        {
            if (auto* boxCol = dynamic_cast<TBoxCollider*>(comp.get()))
            {
                // ボックスコライダーが有効な場合のみ判定
                if (!boxCol->enabled)
                    continue;

                ResolveBoxPushOut(position, radius, height, boxCol->GetWorldOBB(worldMat));
            }
            // 球コライダーの場合の押し出し判定
            else if (auto* sphereCol = dynamic_cast<SphereColliderComponent*>(comp.get()))
            {
                if (!sphereCol->enabled)
                    continue;

                ResolveSpherePushOut(position, radius, sphereCol->GetWorldSphere(worldMat));
            }
        }

        for (const auto& child : obj->GetChildren())
        {
            ResolveDynamicCollisionsRecursive<TBoxCollider, TItemComponent>(position, radius, height, child.get());
        }
    }

    /*
     * @brief OBB（ボックスコライダー）との重なりを解消して位置を押し出す
     */
    static void ResolveBoxPushOut(DirectX::XMFLOAT3& position, float radius, float height,
                                  const DirectX::BoundingOrientedBox& obb)
    {
        // プレイヤーの位置をワールド座標で取得
        DirectX::XMVECTOR playerPosVec = DirectX::XMLoadFloat3(&position);
        DirectX::XMVECTOR boxCenter = DirectX::XMLoadFloat3(&obb.Center);
        DirectX::XMVECTOR quat = DirectX::XMLoadFloat4(&obb.Orientation);
        DirectX::XMVECTOR invQuat = DirectX::XMQuaternionInverse(quat);

        // プレイヤーのワールド座標をボックスのローカル座標系に変換
        DirectX::XMVECTOR diff = DirectX::XMVectorSubtract(playerPosVec, boxCenter);
        DirectX::XMVECTOR localPos = DirectX::XMVector3Rotate(diff, invQuat);
        DirectX::XMFLOAT3 localPosF;
        DirectX::XMStoreFloat3(&localPosF, localPos);

        // プレイヤーのY座標をボックスの高さに制限
        localPosF.y = std::max(localPosF.y, std::min(0.0f, localPosF.y + height));

        // ボックスのローカル座標系での最近接点を計算
        float closestX = std::max(-obb.Extents.x, std::min(localPosF.x, obb.Extents.x));
        float closestY = std::max(-obb.Extents.y, std::min(localPosF.y, obb.Extents.y));
        float closestZ = std::max(-obb.Extents.z, std::min(localPosF.z, obb.Extents.z));

        // プレイヤーのローカル座標と最近接点との距離を計算
        DirectX::XMVECTOR localClosestPoint = DirectX::XMVectorSet(closestX, closestY, closestZ, 0.0f);
        DirectX::XMVECTOR clampedLocalPlayerPos = DirectX::XMLoadFloat3(&localPosF);
        DirectX::XMVECTOR localToClosest = DirectX::XMVectorSubtract(clampedLocalPlayerPos, localClosestPoint);
        float distanceSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(localToClosest));

        // プレイヤーの半径と比較して押し出し判定
        if (distanceSq >= radius * radius)
            return;

        float distance = std::sqrt(distanceSq);
        float pushDist = radius - distance;

        DirectX::XMVECTOR pushDirLocal;

        // 距離がほぼゼロの場合は、押し出し方向をデフォルトの方向に設定
        if (distance > 0.0001f)
        {
            // 最近接点からプレイヤーのローカル座標への方向ベクトルを計算
            pushDirLocal = DirectX::XMVectorScale(localToClosest, 1.0f / distance);
            pushDirLocal = DirectX::XMVectorSetY(pushDirLocal, 0.0f);
            if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(pushDirLocal)) > 0.0001f)
            {
                pushDirLocal = DirectX::XMVector3Normalize(pushDirLocal);
            }
            else
            {
                pushDirLocal = DirectX::XMVectorSet(0.0f, 0.0f, -1.0f, 0.0f);
            }
        }
        else
        {
            // 距離がほぼゼロの場合は、押し出し方向をデフォルトの方向に設定
            pushDirLocal = DirectX::XMVectorSet(0.0f, 0.0f, -1.0f, 0.0f);
        }

        // ローカル座標系での押し出し方向をワールド座標系に変換して、プレイヤーの位置を更新
        DirectX::XMVECTOR pushDirWorld = DirectX::XMVector3Rotate(pushDirLocal, quat);
        DirectX::XMVECTOR actualPos =
            DirectX::XMVectorAdd(playerPosVec, DirectX::XMVectorScale(pushDirWorld, pushDist));
        DirectX::XMStoreFloat3(&position, actualPos);
    }

    /*
     * @brief 境界球との重なりを解消して位置を押し出す
     */
    static void ResolveSpherePushOut(DirectX::XMFLOAT3& position, float radius,
                                     const DirectX::BoundingSphere& objSphere)
    {
        DirectX::XMVECTOR objCenterVec = DirectX::XMLoadFloat3(&objSphere.Center);
        DirectX::XMVECTOR playerVec = DirectX::XMLoadFloat3(&position);

        DirectX::XMVECTOR diff = DirectX::XMVectorSubtract(playerVec, objCenterVec);
        float distanceSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(diff));
        float totalRadius = radius + objSphere.Radius;

        if (distanceSq >= totalRadius * totalRadius)
            return;

        float distance = std::sqrt(distanceSq);
        float pushDist = totalRadius - distance;

        DirectX::XMVECTOR pushDir;
        if (distance > 0.0001f)
        {
            pushDir = DirectX::XMVectorScale(diff, 1.0f / distance);
            pushDir = DirectX::XMVectorSetY(pushDir, 0.0f);
            if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(pushDir)) > 0.0001f)
            {
                pushDir = DirectX::XMVector3Normalize(pushDir);
            }
            else
            {
                pushDir = DirectX::XMVectorSet(0.0f, 0.0f, -1.0f, 0.0f);
            }
        }
        else
        {
            pushDir = DirectX::XMVectorSet(0.0f, 0.0f, -1.0f, 0.0f);
        }

        playerVec = DirectX::XMVectorAdd(playerVec, DirectX::XMVectorScale(pushDir, pushDist));
        DirectX::XMStoreFloat3(&position, playerVec);
    }
};