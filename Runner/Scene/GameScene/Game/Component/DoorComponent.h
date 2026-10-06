#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include "Scene/GameScene/Game/Player/Player.h"
#include "../../../../AudioManager.h"
#include <DirectXMath.h>

class DoorComponent : public IComponent
{
public:
    const char* GetTypeName() const override
    {
        return "Door";
    }

    bool DrawInspector() override
    {
        bool changed = false;
        ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.2f, 1.0f),
                           m_hasFuse ? "Status: FUSE INSERTED (OPEN)" : "Status: NO FUSE (CLOSED)");

        changed |= ImGui::DragFloat3("Fuse Socket Offset", &fuseOffset.x, 0.02f);
        changed |= ImGui::DragFloat3("Door Open Offset", &doorOpenOffset.x, 0.02f);

        if (ImGui::Button(m_hasFuse ? "Force Remove Fuse" : "Force Insert Fuse"))
        {
            m_hasFuse = !m_hasFuse;
            changed = true;
        }
        return changed;
    }

    void OnInstantiated(GameContext& context) override
    {
        auto device = context.deviceResources.GetD3DDevice();
        DirectX::EffectFactory fx(device);
        fx.SetDirectory(L"Resources/Models");

        auto& rm = ResourceManager::GetInstance();
        m_frameModel = rm.GetModelCMO(device, L"Resources/Models/DoorOut.cmo", fx);
        m_doorModel = rm.GetModelCMO(device, L"Resources/Models/Door.cmo", fx);
        m_fuseModel = rm.GetModelCMO(device, L"Resources/Models/Fuse.cmo", fx);

        // ★修正: コライダーの自動追加は行わず、エディタの Add Component から
        // 手動で Sphere Collider を追加して半径を設定するようにしてください。
    }

    void Update(float dt, GameObject* owner, const ICollisionSource* collisionSource) override
    {
        float targetLerp = m_hasFuse ? 1.0f : 0.0f;
        if (m_openLerp != targetLerp)
        {
            float speed = 2.0f * dt;
            if (m_openLerp < targetLerp)
                m_openLerp = std::min(m_openLerp + speed, targetLerp);
            else
                m_openLerp = std::max(m_openLerp - speed, targetLerp);
        }

        // 開いている間はコライダーをオフにして通れるようにする
        if (owner)
        {
            if (auto* col = owner->GetComponent<SphereColliderComponent>())
            {
                col->enabled = (m_openLerp < 0.5f);
            }
        }
    }

    void OnInteract(Player* player)
    {
        auto& inv = player->GetInventory();

        if (m_hasFuse)
        {
            // ヒューズを外して回収する
            m_hasFuse = false;
            AudioManager::GetInstance().PlaySE(L"Resources/Sounds/DoorClose.wav", 0.5f);
        }
        else
        {
            // ヒューズをはめる
            m_hasFuse = true;
            AudioManager::GetInstance().PlaySE(L"Resources/Sounds/DoorOpen.wav", 0.5f);
        }
    }

    void Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                GameObject* owner, bool showHitboxes) override
    {
        if (!owner)
            return;
        auto deviceContext = context.deviceResources.GetD3DDeviceContext();

        auto basePos = owner->GetPosition();
        auto rot = owner->GetRotation();
        auto rotMat = DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(rot.y, rot.x, rot.z);

        if (m_frameModel)
        {
            auto frameWorld = rotMat * DirectX::SimpleMath::Matrix::CreateTranslation(basePos);
            m_frameModel->Draw(deviceContext, context.commonStates, frameWorld, view, proj);
        }

        if (m_doorModel)
        {
            DirectX::SimpleMath::Vector3 currentOpenOffset = doorOpenOffset * m_openLerp;
            auto doorWorld = DirectX::SimpleMath::Matrix::CreateTranslation(currentOpenOffset) * rotMat *
                             DirectX::SimpleMath::Matrix::CreateTranslation(basePos);
            m_doorModel->Draw(deviceContext, context.commonStates, doorWorld, view, proj);
        }

        if (m_hasFuse && m_fuseModel)
        {
            auto fuseWorld = DirectX::SimpleMath::Matrix::CreateTranslation(fuseOffset) * rotMat *
                             DirectX::SimpleMath::Matrix::CreateTranslation(basePos);
            m_fuseModel->Draw(deviceContext, context.commonStates, fuseWorld, view, proj);
        }
    }

    nlohmann::json SaveToJson() const override
    {
        nlohmann::json j;
        j["type"] = GetTypeName();
        j["fuseOffset"] = {fuseOffset.x, fuseOffset.y, fuseOffset.z};
        j["doorOpenOffset"] = {doorOpenOffset.x, doorOpenOffset.y, doorOpenOffset.z};
        return j;
    }

    void LoadFromJson(const nlohmann::json& j) override
    {
        if (j.contains("fuseOffset"))
            fuseOffset = DirectX::XMFLOAT3(j["fuseOffset"][0], j["fuseOffset"][1], j["fuseOffset"][2]);
        if (j.contains("doorOpenOffset"))
            doorOpenOffset = DirectX::XMFLOAT3(j["doorOpenOffset"][0], j["doorOpenOffset"][1], j["doorOpenOffset"][2]);
    }

private:
    std::shared_ptr<DirectX::Model> m_frameModel;
    std::shared_ptr<DirectX::Model> m_doorModel;
    std::shared_ptr<DirectX::Model> m_fuseModel;

    bool m_hasFuse = false;
    float m_openLerp = 0.0f; // 0.0(閉) ～ 1.0(開)

    DirectX::SimpleMath::Vector3 fuseOffset = {1.0f, 0.5f, 0.0f};
    DirectX::SimpleMath::Vector3 doorOpenOffset = {-1.5f, 0.0f, 0.0f};
};