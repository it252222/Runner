#pragma once
#include "ICollisionSource.h"
#include "../Component/SphereColliderComponent.h"
#include "../Component/RigidBodyComponent.h"
#include <DirectXMath.h>

// 物理挙動と当たり判定を計算・適用する静的システムクラス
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
        if (outIsGrounded) *outIsGrounded = false;

        // リジッドボディが存在しない、またはキネマティック設定の場合は処理をスキップ
        if (!rigidBody || rigidBody->isKinematic) return;

        // コライダーが有効で、当たり判定ソースが存在するかどうかをチェック
        bool hasCollider = collider && collider->enabled && collisionSource;

        // 重力を速度に積分し、現在の速度を更新する
        rigidBody->Integrate(dt);

        // まず現在のX速度に基づいてX座標を移動させる
        position.x += rigidBody->velocity.x * dt;
        if (hasCollider)
        {
            // 移動後の位置でコライダーの球体をワールド空間に計算
            auto sphereX = collider->GetWorldSphere(position);

            // X軸方向に移動した結果、壁にめり込んでいるかどうかを判定
            if (collisionSource->CheckWallCollision(sphereX))
            {
                // めり込んでいる場合はX軸の移動をキャンセルして元の位置に戻す
                position.x -= rigidBody->velocity.x * dt;
                // 壁にぶつかったのでX方向の速度をゼロにする
                rigidBody->velocity.x = 0.0f;
            }
        }

        // 次に現在のZ速度に基づいてZ座標を移動させる
        position.z += rigidBody->velocity.z * dt;
        if (hasCollider)
        {
            // 移動後の位置でコライダーの球体をワールド空間に計算
            auto sphereZ = collider->GetWorldSphere(position);

            // Z軸方向に移動した結果、壁にめり込んでいるかどうかを判定
            if (collisionSource->CheckWallCollision(sphereZ))
            {
                // めり込んでいる場合はZ軸の移動をキャンセルして元の位置に戻す
                position.z -= rigidBody->velocity.z * dt;
                // 壁にぶつかったのでZ方向の速度をゼロにする
                rigidBody->velocity.z = 0.0f;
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
                    rigidBody->velocity.x *= (1.0f - rigidBody->drag * dt);
                    rigidBody->velocity.z *= (1.0f - rigidBody->drag * dt);

                    // 呼び出し元が接地フラグを求めている場合は、接地状態としてtrueを返す
                    if (outIsGrounded)
                        *outIsGrounded = true;
                }
            }
        }
    }
};