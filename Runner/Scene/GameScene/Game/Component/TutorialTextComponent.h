#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <string>
#include <memory>
#include <DirectXMath.h>
#include <SimpleMath.h>
#include <GeometricPrimitive.h>
#include "../GameEngine/ImGui/imgui.h"

/**
 * @brief プレイヤーが指定した箱型の範囲に入ると画面上にテキストを表示するコンポーネント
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
        strncpy_s(buf, sizeof(buf), m_text.c_str(), _TRUNCATE);

        // インスペクターでテキスト内容を編集
        if (ImGui::InputText("Display Text", buf, sizeof(buf)))
        {
            m_text = buf;
            changed = true;
        }

        // プレイヤーを検知する範囲を設定
        if (ImGui::DragFloat3("Trigger Extents", &m_triggerExtents.x, 0.1f, 0.1f, 100.0f))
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

    /**
     * @brief コンポーネントの描画処理。エディタ表示時などに検知範囲を箱型ギズモとして表示する。
     */
    void Render(GameContext& context, const DirectX::XMFLOAT3& /*cameraPos*/, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj, GameObject* owner, bool showHitboxes) override
    {
        // エディター用カメラが有効、またはヒットボックス表示がONの時だけ描画する
        if (context.hasOverrideCamera || showHitboxes)
        {
            // デバッグ用の箱モデルがまだ作成されていなければ作成する
            if (!m_debugBox)
            {
                auto deviceContext = context.deviceResources.GetD3DDeviceContext();
                // の基準サイズの箱を作成
                m_debugBox = DirectX::GeometricPrimitive::CreateBox(deviceContext, DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f));
            }

            if (owner && m_debugBox)
            {
                const DirectX::SimpleMath::Vector3& pos = owner->GetPosition();

                // 全体サイズにするために2倍スケールする
                auto world = DirectX::SimpleMath::Matrix::CreateScale(m_triggerExtents * 2.0f) *
                             DirectX::SimpleMath::Matrix::CreateTranslation(pos);

                // 黄色のワイヤーフレームで検知範囲を描画
                m_debugBox->Draw(world, view, proj, DirectX::Colors::Yellow, nullptr, true);
            }
        }
    }

    nlohmann::json SaveToJson() const override
    {
        nlohmann::json j;
        j["type"] = GetTypeName();
        j["text"] = m_text;
        j["extents"] = {m_triggerExtents.x, m_triggerExtents.y, m_triggerExtents.z};
        j["scale"] = m_textScale;
        j["offsetX"] = m_screenOffset.x;
        j["offsetY"] = m_screenOffset.y;
        return j;
    }

    void LoadFromJson(const nlohmann::json& j) override
    {
        m_text = j.value("text", "Tutorial Text");
        if (j.contains("extents") && j["extents"].is_array() && j["extents"].size() == 3)
        {
            m_triggerExtents = DirectX::SimpleMath::Vector3(j["extents"][0], j["extents"][1], j["extents"][2]);
        }
        else
        {
            m_triggerExtents = DirectX::SimpleMath::Vector3(2.5f, 2.5f, 2.5f);
        }
        m_textScale = j.value("scale", 1.0f);
        m_screenOffset.x = j.value("offsetX", 0.0f);
        m_screenOffset.y = j.value("offsetY", 0.0f);
    }

    // ゲッター
    const std::string& GetText() const
    {
        return m_text;
    }
    DirectX::SimpleMath::Vector3 GetTriggerExtents() const
    {
        return m_triggerExtents;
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
    std::string m_text = "Tutorial Text";                               // 表示するテキスト
    DirectX::SimpleMath::Vector3 m_triggerExtents = {2.5f, 2.5f, 2.5f}; // プレイヤーがこの箱の中に入ると表示する
    float m_textScale = 1.0f;                                           // テキストの描画サイズ
    DirectX::SimpleMath::Vector2 m_screenOffset = {0.0f, -200.0f};      // 画面上での描画位置のオフセット

    std::unique_ptr<DirectX::GeometricPrimitive> m_debugBox; // ギズモ描画用の箱モデル
};