#include "pch.h"
#include "BoxColliderComponent.h"
#include "ImGui/imgui.h"
#include <algorithm>

namespace
{
    // スライダーのステップ幅や最小・最大値の定数化
    constexpr float OFFSET_DRAG_SPEED = 0.02f;
    constexpr float EXTENTS_DRAG_SPEED = 0.02f;
    constexpr float MIN_EXTENT = 0.01f;
    constexpr float MAX_EXTENT = 50.0f;

    // JSON読み込み時のデフォルトサイズ
    const DirectX::XMFLOAT3 DEFAULT_EXTENTS = {1.0f, 1.0f, 1.0f};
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

    // コライダーが無効な場合は、以下のパラメータ編集UIを無効化する
    ImGui::BeginDisabled(!enabled);
    {
        // ドアに合わせて移動するかのフラグ
        changed |= ImGui::Checkbox("Move With Door", &moveWithDoor);
        // オフセットを調整するドラッグUI
        changed |= ImGui::DragFloat3("Offset", &offset.x, OFFSET_DRAG_SPEED);
        // 箱の半径（Extents）を調整するドラッグUI
        changed |= ImGui::DragFloat3("Extents", &extents.x, EXTENTS_DRAG_SPEED, MIN_EXTENT, MAX_EXTENT);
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
    // 有効状態を保存
    j["enabled"] = enabled;
    // ドア連動フラグを保存
    j["moveWithDoor"] = moveWithDoor;
    // オフセットを配列形式で保存
    j["offset"] = {offset.x, offset.y, offset.z};
    // サイズ（Extents）を配列形式で保存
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
    // 有効状態を読み込む
    enabled = j.value("enabled", true);
    // ドア連動フラグを読み込む
    moveWithDoor = j.value("moveWithDoor", false);

    // offsetのキーが存在し、配列形式であり、要素数が3であるかをチェック
    if (j.contains("offset") && j["offset"].is_array() && j["offset"].size() == 3)
    {
        offset = DirectX::XMFLOAT3(j["offset"][0], j["offset"][1], j["offset"][2]);
    }

    // extentsのキーが存在し、配列形式であり、要素数が3であるかをチェック
    if (j.contains("extents") && j["extents"].is_array() && j["extents"].size() == 3)
    {
        extents = DirectX::XMFLOAT3(std::max(MIN_EXTENT, j["extents"][0].get<float>()),
                                    std::max(MIN_EXTENT, j["extents"][1].get<float>()),
                                    std::max(MIN_EXTENT, j["extents"][2].get<float>()));
    }
    else
    {
        extents = DEFAULT_EXTENTS;
    }
}