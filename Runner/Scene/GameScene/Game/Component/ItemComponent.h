#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <string>
#include <memory>
#include "../GameEngine/ImGui/imgui.h"
#include "Scene/GameScene/Game/Inventory.h"
#include "Scene/GameScene/Game/Effect/EffectManager.h"
#include "../../../../AudioManager.h"

class ItemComponent : public IComponent
{
public:
    // 定数定義
    static constexpr size_t NAME_BUFFER_SIZE = 64;
    static constexpr float PICKUP_SE_VOLUME = 0.5f;

    const char* GetTypeName() const override
    {
        return "Item";
    }

    bool DrawInspector() override
    {
        bool changed = false;
        char buf[NAME_BUFFER_SIZE];
        strncpy_s(buf, sizeof(buf), itemName.c_str(), _TRUNCATE);

        // アイテムの種類名を入力するUI
        if (ImGui::InputText("Item Type", buf, sizeof(buf)))
        {
            itemName = buf;
            changed = true;
        }
        return changed;
    }

    /**
     * @brief プレイヤーがアイテムを拾ったときの処理
     *
     * @param inventory 格納先のインベントリ
     * @param effectManager エフェクトを発生させるためのマネージャー
     * @param worldPos アイテムが存在していたワールド座標
     *
     * @return インベントリへの追加に成功したらtrue
     */
    bool OnPickedUp(Inventory& inventory, EffectManager* effectManager,
                    const DirectX::SimpleMath::Vector3& worldPos) const
    {
        bool added = false;

        // 名前文字列に応じた専用のアイテムインスタンスを生成してインベントリに追加
        if (itemName == "Golden Bar")
        {
            added = inventory.AutoAddItem(std::make_shared<GoldenBarItem>());
        }
        else if (itemName == "Utah Teapot")
        {
            added = inventory.AutoAddItem(std::make_shared<UtahTeapotItem>());
        }
        else if (itemName == "Fuse")
        {
            added = inventory.AutoAddItem(std::make_shared<FuseItem>());
        }
        else if (itemName == "USB")
        {
            added = inventory.AutoAddItem(std::make_shared<USBItem>());
        }

        // アイテムの取得に成功した場合の演出
        if (added)
        {
            AudioManager::GetInstance().PlaySE(L"Resources/Sounds/GetItem.wav", PICKUP_SE_VOLUME);

            if (effectManager)
            {
                // 金塊をイメージしたカラーでスパークルエフェクトを再生
                const DirectX::SimpleMath::Color goldColor(1.0f, 0.85f, 0.2f, 1.0f);
                effectManager->PlayEffect(worldPos, EffectPresets::Sparkle, goldColor);
            }
        }

        return added;
    }

    nlohmann::json SaveToJson() const override
    {
        nlohmann::json j;
        j["type"] = GetTypeName();
        j["itemName"] = itemName;
        return j;
    }

    void LoadFromJson(const nlohmann::json& j) override
    {
        itemName = j.value("itemName", "Golden Bar");
    }

    std::string itemName = "Golden Bar";
};