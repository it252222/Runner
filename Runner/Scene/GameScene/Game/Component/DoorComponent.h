#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include "../GameEngine/Engine/Component/BoxColliderComponent.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include "../Player/Player.h"
#include "../../../../AudioManager.h"
#include "../GameEngine/ImGui/imgui.h"
#include <DirectXMath.h>
#include <algorithm>
#include <vector>
#include <string>
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include "../GameEngine/EngineRenderState.h"

class DoorComponent : public IComponent
{
public:
    // 定数定義
    static constexpr float DOOR_OPEN_SPEED = 2.0f;
    static constexpr float DOOR_SE_VOLUME = 0.5f;
    static constexpr size_t PREFAB_NAME_MAX_LEN = 256;

    const char* GetTypeName() const override
    {
        return "Door";
    }

    bool DrawInspector() override
    {
        bool changed = false;

        // 状態に応じたテキストカラー表示
        const ImVec4 statusColor = ImVec4(0.2f, 1.0f, 0.2f, 1.0f);
        ImGui::TextColored(statusColor, m_hasFuse ? "Status: FUSE INSERTED (OPEN)" : "Status: NO FUSE (CLOSED)");

        ImGui::Separator();
        ImGui::Text("Prefab Links (for internal sliding meshes):");

        if (ImGui::InputText("Door Prefab", m_doorPrefabName, sizeof(m_doorPrefabName)))
            changed = true;
        if (ImGui::InputText("Fuse Prefab", m_fusePrefabName, sizeof(m_fusePrefabName)))
            changed = true;

        if (ImGui::Button("Reload From Prefab"))
        {
            m_isLoaded = false;
            changed = true;
        }

        ImGui::Separator();

        changed |= ImGui::DragFloat3("Scale", &scale.x, 0.05f);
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
        LoadModels(context);
    }

    void Update(float dt, GameObject* owner, const ICollisionSource* /* collisionSource */) override
    {
        if (!owner)
            return;

        bool isPlaying = EngineRenderState::GetInstance().IsPlaying();

        // エディター等でゲームが再生されていない場合は、初期位置を記録して終了
        if (!isPlaying)
        {
            StoreInitialBoxOffsets(owner);
            m_isInitialized = true;
            return;
        }

        // ゲーム再生開始時の初回セットアップ
        if (!m_isInitialized)
        {
            StoreInitialBoxOffsets(owner);
            m_isInitialized = true;
            UpdateBoxColliderOffsets(owner);
        }

        // 開閉アニメーションの線形補間（変化したフレームのみコライダーを更新）
        float targetLerp = m_hasFuse ? 1.0f : 0.0f;
        if (m_openLerp != targetLerp)
        {
            float speed = DOOR_OPEN_SPEED * dt;
            if (m_openLerp < targetLerp)
                m_openLerp = std::min(m_openLerp + speed, targetLerp);
            else
                m_openLerp = std::max(m_openLerp - speed, targetLerp);

            UpdateBoxColliderOffsets(owner);
        }
    }

    // GameManagerでのUI表示用に、ヒューズソケットのワールド座標を計算して返す
    DirectX::SimpleMath::Vector3 GetFuseWorldPosition(GameObject* owner) const
    {
        if (!owner)
            return DirectX::SimpleMath::Vector3::Zero;

        const auto& basePos = owner->GetPosition();
        const auto& rot = owner->GetRotation();

        auto scaleMat = DirectX::SimpleMath::Matrix::CreateScale(scale);
        auto offsetMat = DirectX::SimpleMath::Matrix::CreateTranslation(fuseOffset);
        auto rotMat = DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(rot.y, rot.x, rot.z);
        auto transMat = DirectX::SimpleMath::Matrix::CreateTranslation(basePos);

        auto fuseWorld = scaleMat * offsetMat * rotMat * transMat;
        return DirectX::SimpleMath::Vector3(fuseWorld._41, fuseWorld._42, fuseWorld._43);
    }

    void OnInteract(Player* player)
    {
        if (!player)
            return;

        if (m_hasFuse)
        {
            // ヒューズがついている場合外してインベントリに戻す
            m_hasFuse = false;
            player->GetInventory().AutoAddItem(std::make_shared<FuseItem>());

            try
            {
                AudioManager::GetInstance().PlaySE(L"Resources/Sounds/Door_Close.wav", DOOR_SE_VOLUME);
            }
            catch (...)
            {
            }
        }
        else
        {
            // インベントリから Fuse を探して消費する
            if (player->GetInventory().RemoveItemByName("Fuse"))
            {
                m_hasFuse = true;

                try
                {
                    AudioManager::GetInstance().PlaySE(L"Resources/Sounds/Door_Open.wav", DOOR_SE_VOLUME);
                }
                catch (...)
                {
                }
            }
        }
    }

    void Render(GameContext& context, const DirectX::XMFLOAT3& /*cameraPos*/, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj, GameObject* owner, bool /*showHitboxes*/) override
    {
        if (!m_isLoaded)
            LoadModels(context);
        if (!owner || (!m_doorModel && !(m_hasFuse && m_fuseModel)))
            return;

        auto deviceContext = context.deviceResources.GetD3DDeviceContext();
        const auto& basePos = owner->GetPosition();
        const auto& rot = owner->GetRotation();

        auto scaleMat = DirectX::SimpleMath::Matrix::CreateScale(scale);
        auto rotMat = DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(rot.y, rot.x, rot.z);
        auto transMat = DirectX::SimpleMath::Matrix::CreateTranslation(basePos);
        auto baseWorld = scaleMat * rotMat * transMat;

        auto drawSetup = [&]() { deviceContext->RSSetState(context.commonStates.CullNone()); };

        if (m_doorModel)
        {
            auto currentLocalOffset = doorOpenOffset * m_openLerp;
            auto offsetMat = DirectX::SimpleMath::Matrix::CreateTranslation(currentLocalOffset);
            auto doorWorld = scaleMat * offsetMat * rotMat * transMat;
            m_doorModel->Draw(deviceContext, context.commonStates, doorWorld, view, proj, false, drawSetup);
        }

        if (m_hasFuse && m_fuseModel)
        {
            auto offsetMat = DirectX::SimpleMath::Matrix::CreateTranslation(fuseOffset);
            auto fuseWorld = scaleMat * offsetMat * rotMat * transMat;
            m_fuseModel->Draw(deviceContext, context.commonStates, fuseWorld, view, proj, false, drawSetup);
        }
        (void)baseWorld;
    }

    nlohmann::json SaveToJson() const override
    {
        nlohmann::json j;
        j["type"] = GetTypeName();
        j["scale"] = {scale.x, scale.y, scale.z};
        j["fuseOffset"] = {fuseOffset.x, fuseOffset.y, fuseOffset.z};
        j["doorOpenOffset"] = {doorOpenOffset.x, doorOpenOffset.y, doorOpenOffset.z};
        j["doorPrefab"] = m_doorPrefabName;
        j["fusePrefab"] = m_fusePrefabName;
        return j;
    }

    void LoadFromJson(const nlohmann::json& j) override
    {
        if (j.contains("scale") && j["scale"].is_array() && j["scale"].size() == 3)
            scale = DirectX::XMFLOAT3(j["scale"][0], j["scale"][1], j["scale"][2]);
        if (j.contains("fuseOffset") && j["fuseOffset"].is_array() && j["fuseOffset"].size() == 3)
            fuseOffset = DirectX::XMFLOAT3(j["fuseOffset"][0], j["fuseOffset"][1], j["fuseOffset"][2]);
        if (j.contains("doorOpenOffset") && j["doorOpenOffset"].is_array() && j["doorOpenOffset"].size() == 3)
            doorOpenOffset = DirectX::XMFLOAT3(j["doorOpenOffset"][0], j["doorOpenOffset"][1], j["doorOpenOffset"][2]);

        if (j.contains("doorPrefab") && j["doorPrefab"].is_string())
        {
            std::string p = j["doorPrefab"];
            strncpy_s(m_doorPrefabName, sizeof(m_doorPrefabName), p.c_str(), _TRUNCATE);
        }
        if (j.contains("fusePrefab") && j["fusePrefab"].is_string())
        {
            std::string p = j["fusePrefab"];
            strncpy_s(m_fusePrefabName, sizeof(m_fusePrefabName), p.c_str(), _TRUNCATE);
        }
    }

    bool IsOpen() const
    {
        return m_hasFuse;
    }

    void ForceSetOpen(bool open)
    {
        m_hasFuse = open;
        m_openLerp = open ? 1.0f : 0.0f;
    }

private:
    // ドアに連動するコライダーの初期位置を保存するヘルパー
    void StoreInitialBoxOffsets(GameObject* owner)
    {
        m_initialBoxOffsets.clear();
        for (auto& comp : owner->GetAllComponents())
        {
            if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
            {
                if (boxCol->moveWithDoor)
                    m_initialBoxOffsets.push_back(boxCol->offset);
            }
        }
    }

    // コライダーの追従処理
    void UpdateBoxColliderOffsets(GameObject* owner)
    {
        auto currentLocalOffset = doorOpenOffset * m_openLerp;

        size_t boxIdx = 0;
        // フラグがONになっている BoxCollider だけをドアと一緒に相対移動させる
        for (auto& comp : owner->GetAllComponents())
        {
            if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
            {
                if (boxCol->moveWithDoor && boxIdx < m_initialBoxOffsets.size())
                {
                    // ローカルの初期オフセットに、アニメーションによるスライド量を足す
                    boxCol->offset = m_initialBoxOffsets[boxIdx] + currentLocalOffset;
                    boxIdx++;
                }
            }
        }
    }

    std::string ExtractModelPathFromPrefab(const std::string& prefabName) const
    {
        if (prefabName.empty())
            return "";
        namespace fs = std::filesystem;
        fs::path p = fs::current_path() / "Runner" / "Resources" / "PrefabData" / (prefabName + ".json");
        if (!fs::exists(p))
            p = fs::current_path() / "Resources" / "PrefabData" / (prefabName + ".json");

        if (fs::exists(p))
        {
            std::ifstream file(p);
            if (file.is_open())
            {
                nlohmann::json j;
                try
                {
                    file >> j;
                    if (j.contains("components") && j["components"].is_array())
                    {
                        for (const auto& comp : j["components"])
                        {
                            if (comp.value("type", "") == "Mesh Renderer")
                            {
                                for (auto it = comp.begin(); it != comp.end(); ++it)
                                {
                                    if (it.value().is_string())
                                    {
                                        std::string val = it.value();
                                        if (val.size() >= 4 && val.compare(val.size() - 4, 4, ".cmo") == 0)
                                            return val;
                                    }
                                }
                            }
                        }
                    }
                }
                catch (...)
                {
                }
            }
        }
        return "";
    }

    void LoadModels(GameContext& context)
    {
        if (m_isLoaded)
            return;

        auto device = context.deviceResources.GetD3DDevice();
        DirectX::EffectFactory fx(device);
        fx.SetDirectory(L"Resources/Models");

        auto& rm = ResourceManager::GetInstance();

        std::string doorPath = ExtractModelPathFromPrefab(m_doorPrefabName);
        if (!doorPath.empty())
        {
            size_t outSize = 0;
            wchar_t wPath[PREFAB_NAME_MAX_LEN];
            mbstowcs_s(&outSize, wPath, PREFAB_NAME_MAX_LEN, doorPath.c_str(), _TRUNCATE);
            m_doorModel = rm.GetModelCMO(device, wPath, fx);
        }

        std::string fusePath = ExtractModelPathFromPrefab(m_fusePrefabName);
        if (!fusePath.empty())
        {
            size_t outSize = 0;
            wchar_t wPath[PREFAB_NAME_MAX_LEN];
            mbstowcs_s(&outSize, wPath, PREFAB_NAME_MAX_LEN, fusePath.c_str(), _TRUNCATE);
            m_fuseModel = rm.GetModelCMO(device, wPath, fx);
        }

        m_isLoaded = true;
    }

    std::shared_ptr<DirectX::Model> m_doorModel;
    std::shared_ptr<DirectX::Model> m_fuseModel;
    bool m_isLoaded = false;
    bool m_hasFuse = false;
    float m_openLerp = 0.0f;
    bool m_isInitialized = false;
    std::vector<DirectX::SimpleMath::Vector3> m_initialBoxOffsets;

    DirectX::SimpleMath::Vector3 scale = {1.0f, 2.0f, 1.0f};
    DirectX::SimpleMath::Vector3 fuseOffset = {1.0f, 0.5f, 0.0f};
    DirectX::SimpleMath::Vector3 doorOpenOffset = {-1.5f, 0.0f, 0.0f};

    char m_doorPrefabName[PREFAB_NAME_MAX_LEN] = "Door";
    char m_fusePrefabName[PREFAB_NAME_MAX_LEN] = "";
};