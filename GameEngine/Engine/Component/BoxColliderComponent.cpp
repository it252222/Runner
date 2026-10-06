#include "pch.h"
#include "BoxColliderComponent.h"
#include "ImGui/imgui.h"

bool BoxColliderComponent::DrawInspector()
{
    bool changed = false;
    changed |= ImGui::Checkbox("Enabled", &enabled);
    changed |= ImGui::Checkbox("Move with Door", &moveWithDoor); // ★追加: インスペクタ用UI

    // 有効/無効でグレーアウトさせる
    ImGui::BeginDisabled(!enabled);
    changed |= ImGui::DragFloat3("Offset", &offset.x, 0.05f);
    changed |= ImGui::DragFloat3("Extents", &extents.x, 0.05f, 0.01f, 100.0f);
    ImGui::EndDisabled();

    return changed;
}

nlohmann::json BoxColliderComponent::SaveToJson() const
{
    nlohmann::json j;
    j["type"] = GetTypeName();
    j["enabled"] = enabled;
    j["moveWithDoor"] = moveWithDoor;
    j["offset"] = { offset.x, offset.y, offset.z };
    j["extents"] = { extents.x, extents.y, extents.z };
    return j;
}

void BoxColliderComponent::LoadFromJson(const nlohmann::json& j)
{
    enabled = j.value("enabled", true);
    moveWithDoor = j.value("moveWithDoor", true);

    // JSONに配列として保存されているか安全にチェックして読み込む
    if (j.contains("offset") && j["offset"].is_array() && j["offset"].size() == 3)
    {
        offset = DirectX::XMFLOAT3(j["offset"][0], j["offset"][1], j["offset"][2]);
    }
    if (j.contains("extents") && j["extents"].is_array() && j["extents"].size() == 3)
    {
        extents = DirectX::XMFLOAT3(j["extents"][0], j["extents"][1], j["extents"][2]);
    }
}