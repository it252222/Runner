#include "pch.h"
#include "SphereColliderComponent.h"
#include "ImGui/imgui.h"
#include <algorithm>
#include <cmath>

namespace
{
    // スライダーのステップ幅や最小・最大値の定数化
    constexpr float OFFSET_DRAG_SPEED = 0.02f;
    constexpr float RADIUS_DRAG_SPEED = 0.02f;
    constexpr float MIN_RADIUS = 0.01f;
    constexpr float MAX_RADIUS = 10.0f;

    // JSON読み込み時のデフォルト半径
    constexpr float DEFAULT_RADIUS = 0.4f;
}

/*
 * @brief インスペクタに球コライダーの設定を描画する
 *
 * @return 値が変更された場合はtrue
 */
bool SphereColliderComponent::DrawInspector()
{
    bool changed = false;

    // コライダーの有効/無効を切り替えるチェックボックス
    changed |= ImGui::Checkbox("Enabled", &enabled);

    // コライダーが無効な場合は、以下のパラメータ編集UIを無効化する
    ImGui::BeginDisabled(!enabled);
    {
        // オフセットを調整するドラッグUI
        changed |= ImGui::DragFloat3("Offset", &offset.x, OFFSET_DRAG_SPEED);
        // 球の半径を調整するドラッグUI
        changed |= ImGui::DragFloat("Radius", &radius, RADIUS_DRAG_SPEED, MIN_RADIUS, MAX_RADIUS);
    }
    ImGui::EndDisabled();

    return changed;
}

/*
 * @brief ワールド空間における境界球を計算して取得する
 *
 * @param ownerPos 所有しているオブジェクトのワールド座標
 * @param ownerRot 所有しているオブジェクトのワールド回転
 *
 * @return 計算されたワールド空間上のBoundingSphere
 */
DirectX::BoundingSphere SphereColliderComponent::GetWorldSphere(const DirectX::XMFLOAT3& ownerPos,
                                                                const DirectX::XMFLOAT3& ownerRot) const
{
    // 戻り値となる境界球の構造体
    DirectX::BoundingSphere sphere;
    // 球の半径を設定
    sphere.Radius = radius;

    // オフセットがゼロの場合は回転計算を行わずそのまま中心座標とする
    if (offset.x == 0.0f && offset.y == 0.0f && offset.z == 0.0f)
    {
        sphere.Center = ownerPos;
        return sphere;
    }

    // 回転がゼロの場合は行列変換を行わずオフセットを直接加算する
    if (ownerRot.x == 0.0f && ownerRot.y == 0.0f && ownerRot.z == 0.0f)
    {
        sphere.Center = DirectX::XMFLOAT3(ownerPos.x + offset.x, ownerPos.y + offset.y, ownerPos.z + offset.z);
        return sphere;
    }

    // オブジェクトの回転から回転行列を生成
    DirectX::XMMATRIX rotMat = DirectX::XMMatrixRotationRollPitchYaw(ownerRot.x, ownerRot.y, ownerRot.z);
    // ローカルのオフセット座標をXMVECTORにロード
    DirectX::XMVECTOR offsetVec = DirectX::XMLoadFloat3(&offset);
    // ローカルオフセットを回転行列で変換
    DirectX::XMVECTOR rotatedOffset = DirectX::XMVector3TransformNormal(offsetVec, rotMat);

    // 計算結果のXMVECTORからXMFLOAT3にストアして戻す
    DirectX::XMFLOAT3 finalOffset;
    DirectX::XMStoreFloat3(&finalOffset, rotatedOffset);

    // オブジェクトのワールド座標に、回転後のオフセットを足して球の中心座標とする
    sphere.Center =
        DirectX::XMFLOAT3(ownerPos.x + finalOffset.x, ownerPos.y + finalOffset.y, ownerPos.z + finalOffset.z);

    // 構築した境界球を返す
    return sphere;
}

/*
 * @brief ワールド変換行列から境界球を計算して取得する
 *
 * @param worldMatrix 所有しているオブジェクトのワールド変換行列
 *
 * @return 計算されたワールド空間上のBoundingSphere
 */
DirectX::BoundingSphere SphereColliderComponent::GetWorldSphere(DirectX::CXMMATRIX worldMatrix) const
{
    DirectX::BoundingSphere sphere;
    // ローカルオフセットをワールド行列で変換し、球の中心座標を求める
    const DirectX::XMVECTOR worldCenter = DirectX::XMVector3TransformCoord(DirectX::XMLoadFloat3(&offset), worldMatrix);
    DirectX::XMStoreFloat3(&sphere.Center, worldCenter);

    // ワールド行列からスケール成分を取り出し、最大軸のスケールで半径を拡縮する
    DirectX::XMVECTOR scale;
    DirectX::XMVECTOR rotQuat;
    DirectX::XMVECTOR trans;
    if (DirectX::XMMatrixDecompose(&scale, &rotQuat, &trans, worldMatrix))
    {
        DirectX::XMFLOAT3 s;
        DirectX::XMStoreFloat3(&s, scale);
        const float maxScale = std::max(std::abs(s.x), std::max(std::abs(s.y), std::abs(s.z)));
        sphere.Radius = radius * maxScale;
    }
    else
    {
        // 行列分解に失敗した場合は元の半径をそのまま使用する
        sphere.Radius = radius;
    }

    return sphere;
}

/*
 * @brief 現在のコンポーネントの状態をJSONに書き出して保存する
 *
 * @return 構築されたJSONオブジェクト
 */
nlohmann::json SphereColliderComponent::SaveToJson() const
{
    nlohmann::json j;
    // 自身の型名を書き込む
    j["type"] = GetTypeName();
    // 有効状態を保存
    j["enabled"] = enabled;
    // オフセットを配列形式で保存
    j["offset"] = {offset.x, offset.y, offset.z};
    // 半径を保存
    j["radius"] = radius;

    return j;
}

/*
 * @brief JSONデータからコンポーネントの状態を復元する
 *
 * @param j 読み込む対象のJSONデータ
 *
 * @return なし
 */
void SphereColliderComponent::LoadFromJson(const nlohmann::json& j)
{
    // 有効状態を読み込む
    enabled = j.value("enabled", true);

    // offsetのキーが存在し、配列形式であり、要素数が3であるかをチェック
    if (j.contains("offset") && j["offset"].is_array() && j["offset"].size() == 3)
    {
        // JSON配列からXYZの各成分を読み込んで復元
        offset = DirectX::XMFLOAT3(j["offset"][0], j["offset"][1], j["offset"][2]);
    }

    // 半径を読み込む
    radius = j.value("radius", DEFAULT_RADIUS);
}