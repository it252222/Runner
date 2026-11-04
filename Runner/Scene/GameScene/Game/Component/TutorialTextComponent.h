#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <string>
#include <DirectXMath.h>
#include <SimpleMath.h>
#include "../GameEngine/ImGui/imgui.h"

/**
 * @brief プレイヤーが一定距離に入ると画面上にテキストを表示するコンポーネント
 */
class TutorialTextComponent : public IComponent
{
public:
    static constexpr size_t TEXT_BUFFER_SIZE = 256;

    const char* GetTypeName() const override
    {
        return "TutorialText";
    }

    bool DrawInspector() override
    {
        bool changed = false;

        char buf[TEXT_BUFFER_SIZE];
        strcpy_s(buf, sizeof(buf), m_text.c_str());

        // インスペクターでテキスト内容を編集
        if (ImGui::InputText("Display Text", buf, sizeof(buf)))
        {
            m_text = buf;
            changed = true;
        }

        // プレイヤーを検知する半径を設定
        if (ImGui::DragFloat("Trigger Radius", &m_triggerRadius, 0.1f, 1.0f, 100.0f))
        {
            changed = true;
        }

        // 表示する文字の大きさを設定
        if (ImGui::DragFloat("Text Scale", &m_textScale, 0.1f, 0.5f, 5.0f))
        {
            changed = true;
        }

        // 画面上での表示位置のオフセット設定
        if (ImGui::DragFloat2("Screen Offset (X,Y)", &m_screenOffset.x, 1.0f, -500.0f, 500.0f))
        {
            changed = true;
        }

        return changed;
    }

    nlohmann::json SaveToJson() const override
    {
        nlohmann::json j;
        j["type"] = GetTypeName();
        j["text"] = m_text;
        j["radius"] = m_triggerRadius;
        j["scale"] = m_textScale;
        j["offsetX"] = m_screenOffset.x;
        j["offsetY"] = m_screenOffset.y;
        return j;
    }

    void LoadFromJson(const nlohmann::json& j) override
    {
        m_text = j.value("text", "Tutorial Text");
        m_triggerRadius = j.value("radius", 5.0f);
        m_textScale = j.value("scale", 1.0f);
        m_screenOffset.x = j.value("offsetX", 0.0f);
        m_screenOffset.y = j.value("offsetY", 0.0f);
    }

    // --- ゲッター ---
    const std::string& GetText() const
    {
        return m_text;
    }
    float GetTriggerRadius() const
    {
        return m_triggerRadius;
    }
    float GetTextScale() const
    {
        return m_textScale;
    }
    DirectX::SimpleMath::Vector2 GetScreenOffset() const
    {
        return m_screenOffset;
    }

private:
    std::string m_text = "Tutorial Text";                          // 表示するテキスト
    float m_triggerRadius = 5.0f;                                  // プレイヤーがこの距離に入ると表示する
    float m_textScale = 1.0f;                                      // テキストの描画サイズ
    DirectX::SimpleMath::Vector2 m_screenOffset = {0.0f, -200.0f}; // 画面上での描画位置のオフセット
};