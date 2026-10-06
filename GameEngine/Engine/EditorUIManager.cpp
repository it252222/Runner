#include "pch.h"
#include "EditorUIManager.h"
#include "Game.h"
#include "ImGui/imgui.h"
#include "InputManager.h"
#include "EditorSelection.h"
#include "EngineRenderState.h"

#include "Component/ComponentOwner.h" 
#include "Component/SphereColliderComponent.h"
#include "Component/RigidBodyComponent.h"
#include "System/PrefabManager.h"

#include <filesystem>

namespace fs = std::filesystem;

static fs::path GetPrefabDirectory() {
    fs::path p = fs::current_path() / "Runner" / "Resources" / "PrefabData";
    if (fs::exists(p)) return p;
    p = fs::current_path() / "Resources" / "PrefabData";
    if (fs::exists(p)) return p;
    fs::path defaultPath = fs::current_path() / "Runner" / "Resources" / "PrefabData";
    try { fs::create_directories(defaultPath); }
    catch (...) {}
    return defaultPath;
}

void EditorUIManager::Initialize()
{}

void EditorUIManager::Update(Game* game)
{
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_MenuBar;

    ImGui::Begin("Editor DockSpace", nullptr, window_flags);
    ImGui::PopStyleVar(3);

    ImGuiID dockspace_id = ImGui::GetID("MyDockSpace");
    ImGuiDockNodeFlags dockFlags = ImGuiDockNodeFlags_NoSplit | ImGuiDockNodeFlags_NoResize;
    ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockFlags);

    // Scene Control
    ImGui::Begin("Scene Control");

    bool isPlaying = EngineRenderState::GetInstance().IsPlaying();
    if (isPlaying)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.9f, 0.3f, 0.3f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        if (ImGui::Button(" [STOP] "))
        {
            EngineRenderState::GetInstance().SetPlaying(false);
            if (OnStopPressed) OnStopPressed();
        }
        ImGui::PopStyleColor(3);
    }
    else
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.7f, 0.2f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.8f, 0.3f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.4f, 0.9f, 0.4f, 1.0f));
        if (ImGui::Button(" [PLAY] "))
        {
            EngineRenderState::GetInstance().SetPlaying(true);
        }
        ImGui::PopStyleColor(3);
    }

    ImGui::SameLine(0.0f, 20.0f);
    ImGui::Text("Scene:");
    ImGui::SameLine();
    for (const auto& scene : RegisteredScenes)
    {
        if (ImGui::Button(scene.name.c_str()))
        {
            if (OnSceneChangeRequested) OnSceneChangeRequested(scene.id);
        }
        ImGui::SameLine();
    }
    ImGui::End();

    ImGuiWindowFlags panelFlags = ImGuiWindowFlags_NoCollapse;

    // Game View
    ImGui::Begin("Game View", nullptr, panelFlags);
    ImVec2 regionSize = ImGui::GetContentRegionAvail();
    ImVec2 cursorPos = ImGui::GetCursorScreenPos();
    InputManager::GetInstance().SetGameViewRect(
        cursorPos.x, cursorPos.y, regionSize.x, regionSize.y,
        static_cast<float>(game->GetGameScreenWidth()), static_cast<float>(game->GetGameScreenHeight()));
    if (game->GetGameSRV()) ImGui::Image((ImTextureID)game->GetGameSRV(), regionSize);
    ImGui::End();

    // Scene View
    ImGui::Begin("Scene View", nullptr, panelFlags);
    ImVec2 scenePos = ImGui::GetCursorScreenPos();
    ImVec2 sceneRegionSize = ImGui::GetContentRegionAvail();
    if (game->GetSceneSRV()) ImGui::Image((ImTextureID)game->GetSceneSRV(), sceneRegionSize);

    if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        ImVec2 mousePos = ImGui::GetMousePos();
        float mouseX = mousePos.x - scenePos.x;
        float mouseY = mousePos.y - scenePos.y;

        DirectX::XMMATRIX view, proj;
        DirectX::XMFLOAT3 pos;

        if (EngineRenderState::GetInstance().GetOverrideCamera(view, proj, pos))
        {
            DirectX::XMVECTOR rayOriginVec = DirectX::XMVector3Unproject(DirectX::XMVectorSet(mouseX, mouseY, 0.0f, 0.0f), 0, 0, sceneRegionSize.x, sceneRegionSize.y, 0.0f, 1.0f, proj, view, DirectX::XMMatrixIdentity());
            DirectX::XMVECTOR rayTargetVec = DirectX::XMVector3Unproject(DirectX::XMVectorSet(mouseX, mouseY, 1.0f, 0.0f), 0, 0, sceneRegionSize.x, sceneRegionSize.y, 0.0f, 1.0f, proj, view, DirectX::XMMatrixIdentity());
            DirectX::XMVECTOR rayDirVec = DirectX::XMVector3Normalize(DirectX::XMVectorSubtract(rayTargetVec, rayOriginVec));

            PickingRay ray;
            DirectX::XMStoreFloat3(&ray.origin, rayOriginVec);
            DirectX::XMStoreFloat3(&ray.direction, rayDirVec);
            EditorSelection::GetInstance().SetPickingRay(ray);
        }
    }
    ImGui::End();

    // Hierarchy
    ImGui::Begin("Hierarchy", nullptr, panelFlags);
    if (ImGui::Button("+ Create Empty Object"))
    {
        if (OnCreateEmptyObjectRequested) OnCreateEmptyObjectRequested();
    }
    ImGui::Separator();

    std::string currentSelectedName = "";
    if (EditorSelection::GetInstance().GetSelectedObject().has_value())
    {
        currentSelectedName = EditorSelection::GetInstance().GetSelectedObject()->name;
    }

    bool isSelectionValid = false;

    if (game && game->GetGameApp())
    {
        auto objects = game->GetGameApp()->GetHierarchyObjects();
        const SelectedObjectInfo* nextSelection = nullptr;

        if (objects.empty()) ImGui::Text("No objects in this scene.");

        for (size_t i = 0; i < objects.size(); ++i)
        {
            const auto& obj = objects[i];
            ImGui::PushID(static_cast<int>(i));
            bool isSelected = (currentSelectedName == obj.name);

            if (ImGui::Selectable(obj.name.c_str(), isSelected))
            {
                nextSelection = &obj;
                if (auto* camera = game->GetEditorCamera()) camera->FocusOn(obj.position);
            }
            else if (!nextSelection && isSelected)
            {
                nextSelection = &obj;
            }
            ImGui::PopID();
        }

        if (nextSelection)
        {
            EditorSelection::GetInstance().SetSelectedObject(*nextSelection);
            isSelectionValid = true;
        }
    }
    else
    {
        ImGui::Text("Scene Objects:");
    }

    // ★追加: Hierarchyの空きスペースへのドラッグ＆ドロップ受け取り処理
    ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, 100.0f));
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
        {
            const char* pathStr = (const char*)payload->Data;
            fs::path droppedPath(pathStr);
            if (droppedPath.extension() == ".json")
            {
                std::string prefabName = droppedPath.stem().string();
                // エンジンから直接GameManagerを呼ばず、コールバックでゲーム側に伝える
                if (OnPrefabDroppedRequested)
                {
                    OnPrefabDroppedRequested(prefabName);
                }
            }
        }
        ImGui::EndDragDropTarget();
    }
    ImGui::End();

    // Inspector
    ImGui::Begin("Inspector", nullptr, panelFlags);

    static std::string s_lastSelectedName;
    static bool s_lastIsPlaying = false;
    static float s_editPos[3] = { 0.0f, 0.0f, 0.0f };

    const auto& selectedObj = EditorSelection::GetInstance().GetSelectedObject();
    isPlaying = EngineRenderState::GetInstance().IsPlaying();

    if (selectedObj.has_value() && isSelectionValid)
    {
        bool selectionChanged = (selectedObj->name != s_lastSelectedName);
        bool justStopped = (s_lastIsPlaying && !isPlaying);

        if (selectionChanged || justStopped)
        {
            s_lastSelectedName = selectedObj->name;
            s_editPos[0] = selectedObj->position.x;
            s_editPos[1] = selectedObj->position.y;
            s_editPos[2] = selectedObj->position.z;
        }

        char nameBuf[256];
        strcpy_s(nameBuf, sizeof(nameBuf), selectedObj->name.c_str());

        if (ImGui::InputText("Name", nameBuf, sizeof(nameBuf)))
        {
            if (selectedObj->setName) selectedObj->setName(nameBuf);
        }

        bool canEdit = static_cast<bool>(selectedObj->setPosition);
        bool changed = ImGui::DragFloat3("Position", s_editPos, 0.05f);

        if (changed && !isPlaying && canEdit)
        {
            selectedObj->setPosition(DirectX::XMFLOAT3(s_editPos[0], s_editPos[1], s_editPos[2]));
        }

        if (isPlaying) ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Cannot edit or save during Play mode");
        else if (!canEdit) ImGui::TextDisabled("Position editing is not supported");

        bool canSave = !isPlaying && static_cast<bool>(selectedObj->saveToFile);
        ImGui::BeginDisabled(!canSave);
        if (ImGui::Button("Save to MapConfig.json")) selectedObj->saveToFile();
        ImGui::EndDisabled();

        ImGui::SameLine();
        bool canDelete = !isPlaying && static_cast<bool>(selectedObj->deleteObject);
        bool isDeleted = false;

        ImGui::BeginDisabled(!canDelete);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.9f, 0.3f, 0.3f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        if (ImGui::Button("Delete Object"))
        {
            selectedObj->deleteObject();
            isDeleted = true;
        }
        ImGui::PopStyleColor(3);
        ImGui::EndDisabled();

        if (!isDeleted && selectedObj->componentOwner)
        {
            ImGui::Separator();
            ImGui::Text("Components");

            const char* removeRequestType = nullptr;

            for (auto& comp : selectedObj->componentOwner->GetAllComponents())
            {
                ImGui::PushID(comp.get());
                ImGui::Text("%s", comp->GetTypeName());

                ImGui::BeginDisabled(isPlaying);
                comp->DrawInspector();
                ImGui::EndDisabled();

                if (!isPlaying && ImGui::SmallButton("Remove"))
                {
                    removeRequestType = comp->GetTypeName();
                }

                ImGui::Separator();
                ImGui::PopID();
            }

            if (!isPlaying)
            {
                if (ImGui::Button("Save as Prefab", ImVec2(-1, 0)))
                {
                    std::string saveName = selectedObj->name;
                    if (saveName.empty()) saveName = "NewPrefab";

                    fs::path saveDir = GetPrefabDirectory();
                    std::string savePath = (saveDir / (saveName + ".json")).string();
                    PrefabManager::GetInstance().SavePrefab(selectedObj->componentOwner, savePath);
                }

                if (ImGui::Button("Add Component")) ImGui::OpenPopup("AddComponentPopup");

                if (ImGui::BeginPopup("AddComponentPopup"))
                {
                    bool itemDrawn = false;
                    for (const auto& compName : PrefabManager::GetInstance().GetRegisteredComponentNames())
                    {
                        bool hasComp = false;
                        for (const auto& existingComp : selectedObj->componentOwner->GetAllComponents())
                        {
                            if (compName == existingComp->GetTypeName())
                            {
                                hasComp = true;
                                break;
                            }
                        }

                        if (compName == "Box Collider") hasComp = false;

                        if (!hasComp)
                        {
                            if (ImGui::Selectable(compName.c_str()))
                            {
                                auto newComp = PrefabManager::GetInstance().CreateComponentByName(compName);
                                if (newComp) selectedObj->componentOwner->AddComponent(std::move(newComp));
                            }
                            itemDrawn = true;
                        }
                    }

                    if (!itemDrawn) ImGui::TextDisabled("No components available");
                    ImGui::EndPopup();
                }
            }

            if (removeRequestType)
            {
                std::string req(removeRequestType);
                if (req == "Sphere Collider") selectedObj->componentOwner->RemoveComponent<SphereColliderComponent>();
                else if (req == "RigidBody") selectedObj->componentOwner->RemoveComponent<RigidBodyComponent>();
            }
        }
    }
    else
    {
        s_lastSelectedName.clear();
        ImGui::Text("No object selected.");
    }

    s_lastIsPlaying = isPlaying;
    ImGui::End();

    // Asset Browser
    ImGui::Begin("Asset Browser", nullptr, panelFlags);

    static fs::path rootPath = GetPrefabDirectory();
    static fs::path currentPath = rootPath;
    if (!fs::exists(currentPath)) currentPath = rootPath;

    if (ImGui::Button("<- Back") && currentPath != rootPath && currentPath.has_parent_path())
    {
        currentPath = currentPath.parent_path();
    }
    ImGui::SameLine();

    std::string displayPath = currentPath.string();
    size_t rootPos = displayPath.find(rootPath.filename().string());
    if (rootPos != std::string::npos) displayPath = displayPath.substr(rootPos);
    ImGui::Text("%s", displayPath.c_str());
    ImGui::Separator();

    float thumbnailSize = 72.0f;
    float padding = 16.0f;
    float cellSize = thumbnailSize + padding;
    float panelWidth = ImGui::GetContentRegionAvail().x;
    int columnCount = std::max(1, static_cast<int>(panelWidth / cellSize));

    if (ImGui::BeginTable("AssetBrowserGrid", columnCount))
    {
        for (const auto& entry : fs::directory_iterator(currentPath))
        {
            const auto& path = entry.path();
            std::string filenameString = path.filename().string();

            if (filenameString.empty() || filenameString[0] == '.') continue;

            ImGui::TableNextColumn();
            ImGui::PushID(filenameString.c_str());

            bool isDir = entry.is_directory();

            if (isDir)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.6f, 0.2f, 0.8f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.9f, 0.7f, 0.3f, 0.9f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1.0f, 0.8f, 0.4f, 1.0f));
            }
            else
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.4f, 0.6f, 0.8f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.5f, 0.7f, 0.9f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.4f, 0.6f, 0.8f, 1.0f));
            }

            std::string buttonLabel = isDir ? "[ DIR ]" : path.extension().string();
            if (buttonLabel.empty()) buttonLabel = "FILE";

            if (ImGui::Button(buttonLabel.c_str(), ImVec2(thumbnailSize, thumbnailSize)))
            {
                if (isDir)
                {
                    currentPath /= path.filename();
                }
                else
                {
                    if (path.extension() == ".json")
                    {
                        SelectedObjectInfo prefabInfo;
                        prefabInfo.name = path.stem().string();
                        prefabInfo.position = DirectX::XMFLOAT3(0, 0, 0);

                        auto tempOwner = std::make_shared<ComponentOwner>();
                        prefabInfo.componentOwner = tempOwner.get();

                        prefabInfo.saveToFile = [path, tempOwner]() {
                            PrefabManager::GetInstance().SavePrefab(tempOwner.get(), path.string());
                            };

                        prefabInfo.setPosition = nullptr;

                        EditorSelection::GetInstance().SetSelectedObject(prefabInfo);
                        isSelectionValid = true;
                    }
                }
            }
            ImGui::PopStyleColor(3);

            if (!isDir && ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
            {
                std::string itemPath = path.string();
                ImGui::SetDragDropPayload("ASSET_PATH", itemPath.c_str(), itemPath.size() + 1);
                ImGui::Text("Drag: %s", filenameString.c_str());
                ImGui::EndDragDropSource();
            }

            ImGui::TextWrapped("%s", filenameString.c_str());
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::End();
    ImGui::End();
}