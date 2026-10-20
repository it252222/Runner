#include "pch.h"
#include "BoxColliderComponent.h"
#include "ImGui/imgui.h"

namespace
{
    // スライダーのステップ幅や最小・最大値の定数
    constexpr float OFFSET_DRAG_SPEED = 0.05f;
    constexpr float EXTENTS_DRAG_SPEED = 0.05f;
    constexpr float MIN_EXTENTS = 0.01f;
    constexpr float MAX_EXTENTS = 100.0f;
}

/*
 * @brief インスペクタにボックスコライダーの設定を描画する
 *
 * @return 値が変更された場合はtrue
 */
bool BoxColliderComponent::DrawInspector()
{
    bool changed = false;

    // コライダーの有効/無効を切り替えるチェックボックス
    changed |= ImGui::Checkbox("Enabled", &enabled);
    // ドアに追従するかどうかの特別な設定フラグ
    changed |= ImGui::Checkbox("Move with Door", &moveWithDoor);

    // コライダーが無効な場合は、サイズの編集UIを無効化させる
    ImGui::BeginDisabled(!enabled);
    {
        // オフセットを調整するドラッグUI
        changed |= ImGui::DragFloat3("Offset", &offset.x, OFFSET_DRAG_SPEED);
        // 箱のサイズを調整するドラッグUI
        changed |= ImGui::DragFloat3("Extents", &extents.x, EXTENTS_DRAG_SPEED, MIN_EXTENTS, MAX_EXTENTS);
    }
    ImGui::EndDisabled();

    return changed;
}

/*
 * @brief 現在のコンポーネントの状態をJSONに書き出して保存する
 *
 * @return 構築されたJSONオブジェクト
 */
nlohmann::json BoxColliderComponent::SaveToJson() const
{
    nlohmann::json j;
    // 自身の型名を書き込む
    j["type"] = GetTypeName();

    // 各種フラグを保存
    j["enabled"] = enabled;
    j["moveWithDoor"] = moveWithDoor;

    // オフセットを配列形式で保存
    j["offset"] = {offset.x, offset.y, offset.z};
    // ボックスのサイズを配列形式で保存
    j["extents"] = {extents.x, extents.y, extents.z};

    return j;
}

/*
 * @brief JSONデータからコンポーネントの状態を復元する
 *
 * @param j 読み込む対象のJSONデータ
 *
 * @return なし
 */
void BoxColliderComponent::LoadFromJson(const nlohmann::json& j)
{
    // フラグを読み込む
    enabled = j.value("enabled", true);
    moveWithDoor = j.value("moveWithDoor", true);

    // offsetが配列として保存されているかを安全にチェックして読み込む
    if (j.contains("offset") && j["offset"].is_array() && j["offset"].size() == 3)
    {
        offset = DirectX::XMFLOAT3(j["offset"][0], j["offset"][1], j["offset"][2]);
    }

    // extentsが配列として保存されているかを安全にチェックして読み込む
    if (j.contains("extents") && j["extents"].is_array() && j["extents"].size() == 3)
    {
        extents = DirectX::XMFLOAT3(j["extents"][0], j["extents"][1], j["extents"][2]);
    }
}