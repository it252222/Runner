#include "pch.h"
#include "RigidBodyComponent.h"
#include "ImGui/imgui.h"
#include "GameObject.h"
#include "SphereColliderComponent.h"
#include "../Physics/PhysicsSystem.h"

namespace
{
    // スライダーのステップ幅や最小・最大値の定数
    constexpr float GRAVITY_SCALE_STEP = 0.05f;
    constexpr float DRAG_STEP = 0.1f;
    constexpr float MIN_DRAG = 0.0f;
    constexpr float MAX_DRAG = 10.0f;
    constexpr float VELOCITY_STEP = 0.1f;
}

/*
 * @brief インスペクタにリジッドボディの設定を描画する
 *
 * @return 値が変更された場合はtrue
 */
bool RigidBodyComponent::DrawInspector()
{
    bool changed = false;

    // 重力を有効にするかどうかのチェックボックス
    changed |= ImGui::Checkbox("Use Gravity", &useGravity);

    // キネマティックかどうかのチェックボックス
    changed |= ImGui::Checkbox("Is Kinematic", &isKinematic);

    // キネマティックが有効な場合は物理パラメータを無効化して編集不能にする
    ImGui::BeginDisabled(isKinematic);
    {
        // 重力の倍率を調整するドラッグUI
        changed |= ImGui::DragFloat("Gravity Scale", &gravityScale, GRAVITY_SCALE_STEP);
        // 空気抵抗を調整するドラッグUI
        changed |= ImGui::DragFloat("Drag", &drag, DRAG_STEP, MIN_DRAG, MAX_DRAG);
        // 現在の速度ベクトルを直接編集できるドラッグUI
        changed |= ImGui::DragFloat3("Velocity", &velocity.x, VELOCITY_STEP);
    }
    ImGui::EndDisabled();

    return changed;
}

/*
 * @brief 毎フレーム呼ばれる更新処理。ここで物理演算システムに処理を委譲する。
 *
 * @param dt 経過時間
 * @param owner コンポーネントを所有するゲームオブジェクト
 * @param collisionSource 当たり判定を行うためのインターフェース
 *
 * @return なし
 */
void RigidBodyComponent::Update(float dt, GameObject* owner, const ICollisionSource* collisionSource)
{
    // オーナーが存在しない、またはキネマティック設定の場合は何もしない
    if (!owner || isKinematic)
        return;

    // 同じオブジェクトにアタッチされているコライダーを取得
    auto* collider = owner->GetComponent<SphereColliderComponent>();

    // オーナーから現在の座標を取得し、物理システム向けに変換する
    auto p = owner->GetPosition();
    DirectX::XMFLOAT3 pos{p.x, p.y, p.z};

    // 物理挙動と、コライダーを使った壁・床への衝突判定・解決を実行する
    PhysicsSystem::ResolveMovement(this, collider, pos, dt, collisionSource);

    // 衝突判定や移動結果が反映された座標を、実際のオブジェクトに適用して更新する
    owner->SetPosition(DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z));
}

/*
 * @brief 物理演算の積分処理を行う
 *
 * @param dt デルタタイム
 *
 * @return なし
 */
void RigidBodyComponent::Integrate(float dt)
{
        // キネマティックの場合は何もしない
        if (isKinematic)
            return;

        // 重力が有効な場合、Y軸下方向へ重力加速度を加算する
        if (useGravity)
        {
            // 重力定数にスケールと経過時間を掛けて速度を落とす
            velocity.y -= 15.0f * gravityScale * dt;
        }
}
