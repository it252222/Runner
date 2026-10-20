#include "pch.h"
#include "SphereColliderComponent.h"
#include "ImGui/imgui.h"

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