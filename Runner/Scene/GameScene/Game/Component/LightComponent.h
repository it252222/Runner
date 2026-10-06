#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <DirectXMath.h>
#include "../GameEngine/ImGui/imgui.h"

enum class LightType
{
    Point,
    Spot
};

class LightComponent : public IComponent
{
public:
    bool enabled = true;
    LightType type = LightType::Point;
    DirectX::XMFLOAT3 color = {1.0f, 1.0f, 1.0f};
    float intensity = 1.0f;
    float range = 10.0f;
    DirectX::XMFLOAT3 direction = {0.0f, 0.0f, 1.0f};
    float innerAngle = DirectX::XMConvertToRadians(15.0f);
    float outerAngle = DirectX::XMConvertToRadians(30.0f);

    LightComponent() = default;
    virtual ~LightComponent() = default;

    const char* GetTypeName() const override
    {
        return "Light";
    }

    bool DrawInspector() override
    {
        bool modified = false;

        // ライト種類の切り替え
        int currentType = static_cast<int>(type);
        const char* typeNames[] = {"Point Light", "Spot Light"};
        if (ImGui::Combo("Light Type", &currentType, typeNames, IM_ARRAYSIZE(typeNames)))
        {
            type = static_cast<LightType>(currentType);
            modified = true;
        }

        // 色の調整 (RGB)
        if (ImGui::ColorEdit3("Color", &color.x))
        {
            modified = true;
        }

        // 強さ (Intensity)
        if (ImGui::DragFloat("Intensity", &intensity, 0.1f, 0.0f, 100.0f))
        {
            modified = true;
        }

        // 届く距離 (Range)
        if (ImGui::DragFloat("Range", &range, 0.5f, 0.1f, 100.0f))
        {
            modified = true;
        }

        // スポットライト専用の設定項目
        if (type == LightType::Spot)
        {
            if (ImGui::DragFloat3("Direction", &direction.x, 0.05f, -1.0f, 1.0f))
            {
                modified = true;
            }

            // 角度の度数法変換用の一時変数
            float innerDeg = DirectX::XMConvertToDegrees(innerAngle);
            float outerDeg = DirectX::XMConvertToDegrees(outerAngle);

            if (ImGui::DragFloat("Inner Angle", &innerDeg, 1.0f, 0.0f, 90.0f))
            {
                innerAngle = DirectX::XMConvertToRadians(innerDeg);
                modified = true;
            }

            if (ImGui::DragFloat("Outer Angle", &outerDeg, 1.0f, 0.0f, 90.0f))
            {
                outerAngle = DirectX::XMConvertToRadians(outerDeg);
                modified = true;
            }
        }

        return modified;
    }

    void Update(float dt, GameObject* owner, const ICollisionSource* collisionSource) override
    {
        (void)dt;
        (void)owner;
        (void)collisionSource;
    }

    nlohmann::json SaveToJson() const override
    {
        nlohmann::json j = IComponent::SaveToJson();
        j["lightType"] = static_cast<int>(type);
        j["color"] = {color.x, color.y, color.z};
        j["intensity"] = intensity;
        j["range"] = range;
        j["direction"] = {direction.x, direction.y, direction.z};
        j["innerAngle"] = innerAngle;
        j["outerAngle"] = outerAngle;
        return j;
    }

    void LoadFromJson(const nlohmann::json& j) override
    {
        if (j.contains("lightType"))
            type = static_cast<LightType>(j["lightType"].get<int>());
        if (j.contains("color") && j["color"].is_array() && j["color"].size() == 3)
        {
            color.x = j["color"][0];
            color.y = j["color"][1];
            color.z = j["color"][2];
        }
        if (j.contains("intensity"))
            intensity = j["intensity"];
        if (j.contains("range"))
            range = j["range"];
        if (j.contains("direction") && j["direction"].is_array() && j["direction"].size() == 3)
        {
            direction.x = j["direction"][0];
            direction.y = j["direction"][1];
            direction.z = j["direction"][2];
        }
        if (j.contains("innerAngle"))
            innerAngle = j["innerAngle"];
        if (j.contains("outerAngle"))
            outerAngle = j["outerAngle"];
    }
};