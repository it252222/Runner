#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <string>
#include <memory>
#include "../GameEngine/ImGui/imgui.h"
#include "Scene/GameScene/Game/Inventory.h"
#include "Scene/GameScene/Game/Effect/EffectManager.h"
#include "../../../../AudioManager.h"

// アイテムのデータと拾われたときの振る舞いを管理するコンポーネント
class ItemComponent : public IComponent
{
public:
    const char* GetTypeName() const override
    {
        return "Item";
    }

    bool DrawInspector() override
    {
        bool changed = false;
        char buf[64];
        strcpy_s(buf, sizeof(buf), itemName.c_str());
        if (ImGui::InputText("Item Type", buf, sizeof(buf)))
        {
            itemName = buf;
            changed = true;
        }
        return changed;
    }

    /**
     * @brief プレイヤーがアイテムを拾ったときの処理
     * @param inventory 格納先のインベントリ
     * @param effectManager エフェクトを発生させるためのマネージャー
     * @param worldPos アイテムが存在していたワールド座標
     * @return インベントリへの追加に成功したらtrue
     */
    bool OnPickedUp(Inventory& inventory, EffectManager* effectManager, const DirectX::SimpleMath::Vector3& worldPos)
    {
        bool added = false;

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

        if (added)
        {
            // 取得時のサウンドを再生
            AudioManager::GetInstance().PlaySE(L"Resources/Sounds/GetItem.wav", 0.5f);

            // ツールを使ったアイテム取得エフェクトの発生！
            if (effectManager)
            {
                // 金塊の色を指定して、Sparkleプリセットで弾けさせる
                DirectX::SimpleMath::Color goldColor(1.0f, 0.85f, 0.2f, 1.0f);

                // worldPosを基準にエフェクトを再生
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