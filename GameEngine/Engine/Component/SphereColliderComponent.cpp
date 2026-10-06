#include "pch.h"
#include "SphereColliderComponent.h"
#include "ImGui/imgui.h"

bool SphereColliderComponent::DrawInspector()
{
    bool changed = false;
    changed |= ImGui::Checkbox("Enabled", &enabled);

    ImGui::BeginDisabled(!enabled);
    changed |= ImGui::DragFloat3("Offset", &offset.x, 0.02f);
    changed |= ImGui::DragFloat("Radius", &radius, 0.02f, 0.01f, 10.0f);
    ImGui::EndDisabled();

    return changed;
}

nlohmann::json SphereColliderComponent::SaveToJson() const
{
    nlohmann::json j;
    j["type"] = GetTypeName();
    j["enabled"] = enabled;
    j["offset"] = { offset.x, offset.y, offset.z };
    j["radius"] = radius;
    return j;
}

void SphereColliderComponent::LoadFromJson(const nlohmann::json& j)
{
    enabled = j.value("enabled", true);
    if (j.contains("offset") && j["offset"].is_array() && j["offset"].size() == 3)
    {
        offset = DirectX::XMFLOAT3(j["offset"][0], j["offset"][1], j["offset"][2]);
    }
    radius = j.value("radius", 0.4f);
}