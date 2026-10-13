#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <DirectXMath.h>
#include <nlohmann/json.hpp>
#include "../GameEngine/ImGui/imgui.h"

class LightComponent : public IComponent
{
public:
    enum class LightType
    {
        Point = 0,
        Spot = 1
    };

    const char* GetTypeName() const override
    {
        return "Light";
    }

    // インスペクターでローカルライトとグローバルライトを両方調整できるようにする
    bool DrawInspector() override
    {
        bool changed = false;

        changed |= ImGui::Checkbox("Enabled", &enabled);

        // --- ローカルライト設定 ---
        if (ImGui::CollapsingHeader("Local Light Settings", ImGuiTreeNodeFlags_DefaultOpen))
        {
            int typeInt = static_cast<int>(type);
            const char* types[] = {"Point Light", "Spot Light"};
            if (ImGui::Combo("Light Type", &typeInt, types, IM_ARRAYSIZE(types)))
            {
                type = static_cast<LightType>(typeInt);
                changed = true;
            }

            changed |= ImGui::ColorEdit3("Color", &color.x);
            changed |= ImGui::DragFloat("Intensity", &intensity, 0.1f, 0.0f, 50.0f);
            changed |= ImGui::DragFloat("Range", &range, 0.5f, 0.1f, 500.0f);

            if (type == LightType::Spot)
            {
                changed |= ImGui::DragFloat3("Direction", &direction.x, 0.05f, -1.0f, 1.0f);
                changed |= ImGui::SliderFloat("Inner Angle", &innerAngle, 0.0f, DirectX::XM_PIDIV2);
                changed |= ImGui::SliderFloat("Outer Angle", &outerAngle, 0.0f, DirectX::XM_PIDIV2);
            }
        }

        // --- グローバルライト設定 (太陽・月・環境光) ---
        if (ImGui::CollapsingHeader("Global Light Settings (Sun / Moon)", ImGuiTreeNodeFlags_DefaultOpen))
        {
            changed |= ImGui::Checkbox("Override Global Light", &overrideGlobalLight);

            if (overrideGlobalLight)
            {
                changed |= ImGui::DragFloat3("Global Dir", &globalDir.x, 0.05f, -1.0f, 1.0f);
                changed |= ImGui::ColorEdit3("Global Color", &globalColor.x);
                changed |= ImGui::DragFloat("Global Intensity", &globalIntensity, 0.1f, 0.0f, 10.0f);
                changed |= ImGui::DragFloat("Ambient Intensity", &ambientIntensity, 0.05f, 0.0f, 5.0f);
            }
        }

        return changed;
    }

    // JSON保存
    nlohmann::json SaveToJson() const override
    {
        nlohmann::json j;
        j["type"] = GetTypeName();
        j["enabled"] = enabled;
        j["lightType"] = static_cast<int>(type);
        j["color"] = {color.x, color.y, color.z};
        j["intensity"] = intensity;
        j["range"] = range;
        j["direction"] = {direction.x, direction.y, direction.z};
        j["innerAngle"] = innerAngle;
        j["outerAngle"] = outerAngle;

        // グローバルライト設定
        j["overrideGlobalLight"] = overrideGlobalLight;
        j["globalDir"] = {globalDir.x, globalDir.y, globalDir.z};
        j["globalColor"] = {globalColor.x, globalColor.y, globalColor.z};
        j["globalIntensity"] = globalIntensity;
        j["ambientIntensity"] = ambientIntensity;

        return j;
    }

    // JSON読込
    void LoadFromJson(const nlohmann::json& j) override
    {
        enabled = j.value("enabled", true);
        type = static_cast<LightType>(j.value("lightType", 0));
        if (j.contains("color") && j["color"].is_array() && j["color"].size() == 3)
        {
            color = DirectX::XMFLOAT3(j["color"][0], j["color"][1], j["color"][2]);
        }
        intensity = j.value("intensity", 2.0f);
        range = j.value("range", 25.0f);
        if (j.contains("direction") && j["direction"].is_array() && j["direction"].size() == 3)
        {
            direction = DirectX::XMFLOAT3(j["direction"][0], j["direction"][1], j["direction"][2]);
        }
        innerAngle = j.value("innerAngle", 0.5f);
        outerAngle = j.value("outerAngle", 0.8f);

        // グローバルライト設定の読込
        overrideGlobalLight = j.value("overrideGlobalLight", false);
        if (j.contains("globalDir") && j["globalDir"].is_array() && j["globalDir"].size() == 3)
        {
            globalDir = DirectX::XMFLOAT3(j["globalDir"][0], j["globalDir"][1], j["globalDir"][2]);
        }
        if (j.contains("globalColor") && j["globalColor"].is_array() && j["globalColor"].size() == 3)
        {
            globalColor = DirectX::XMFLOAT3(j["globalColor"][0], j["globalColor"][1], j["globalColor"][2]);
        }
        globalIntensity = j.value("globalIntensity", 0.5f);
        ambientIntensity = j.value("ambientIntensity", 0.2f);
    }

public:
    bool enabled = true;
    LightType type = LightType::Point;
    DirectX::XMFLOAT3 color = {1.0f, 0.95f, 0.8f};
    float intensity = 2.0f;
    float range = 25.0f;
    DirectX::XMFLOAT3 direction = {0.0f, -1.0f, 0.0f};
    float innerAngle = 0.5f;
    float outerAngle = 0.8f;

    // --- グローバルライト用パラメータ ---
    bool overrideGlobalLight = false;
    DirectX::XMFLOAT3 globalDir = {0.5f, -1.0f, 0.5f};
    DirectX::XMFLOAT3 globalColor = {0.8f, 0.9f, 1.0f};
    float globalIntensity = 0.5f;
    float ambientIntensity = 0.2f;
};