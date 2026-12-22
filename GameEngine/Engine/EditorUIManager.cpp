#include "pch.h"
#include "ImGui/imgui.h"

#include "Game.h"

#include "EditorUIManager.h"
#include "EditorSelection.h"
#include "EngineRenderState.h"
#include "InputManager.h"

#include "Component/ComponentOwner.h"
#include "Component/SphereColliderComponent.h"
#include "Component/RigidBodyComponent.h"
#include "System/PrefabManager.h"

#include <algorithm>
#include <filesystem>

#include "Component/GameObject.h"

namespace
{
    // UIカラー定義
    const ImVec4 COLOR_STOP_BASE(0.8f, 0.2f, 0.2f, 1.0f);
    const ImVec4 COLOR_STOP_HOVER(0.9f, 0.3f, 0.3f, 1.0f);
    const ImVec4 COLOR_STOP_ACTIVE(1.0f, 0.4f, 0.4f, 1.0f);

    const ImVec4 COLOR_PLAY_BASE(0.2f, 0.7f, 0.2f, 1.0f);
    const ImVec4 COLOR_PLAY_HOVER(0.3f, 0.8f, 0.3f, 1.0f);
    const ImVec4 COLOR_PLAY_ACTIVE(0.4f, 0.9f, 0.4f, 1.0f);

    const ImVec4 COLOR_DIR_BASE(0.8f, 0.6f, 0.2f, 0.8f);
    const ImVec4 COLOR_DIR_HOVER(0.9f, 0.7f, 0.3f, 0.9f);
    const ImVec4 COLOR_DIR_ACTIVE(1.0f, 0.8f, 0.4f, 1.0f);

    const ImVec4 COLOR_FILE_BASE(0.2f, 0.4f, 0.6f, 0.8f);
    const ImVec4 COLOR_FILE_HOVER(0.3f, 0.5f, 0.7f, 0.9f);
    const ImVec4 COLOR_FILE_ACTIVE(0.4f, 0.6f, 0.8f, 1.0f);

    // UIサイズ・レイアウト定義
    constexpr float ASSET_THUMBNAIL_SIZE = 72.0f;
    constexpr float ASSET_CELL_PADDING = 16.0f;

    // 循環参照チェック（droppedObj が targetParent の祖先になっていないか）
    bool IsAncestorOf(const GameObject* candidateAncestor, const GameObject* node)
    {
        const GameObject* cur = node;
        while (cur)
        {
            if (cur == candidateAncestor)
                return true;
            cur = cur->GetParent();
        }
        return false;
    }
}

// プレハブのディレクトリを取得する関数
static std::filesystem::path GetPrefabDirectory()
{
    // PrefabDataディレクトリを探す
    std::filesystem::path p = std::filesystem::current_path() / "Runner" / "Resources" / "PrefabData";
    if (std::filesystem::exists(p))
        return p;
    p = std::filesystem::current_path() / "Resources" / "PrefabData";
    if (std::filesystem::exists(p))
        return p;

    // PrefabDataディレクトリが存在しない場合は作成する
    std::filesystem::path defaultPath = std::filesystem::current_path() / "Runner" / "Resources" / "PrefabData";
    try
    {
        std::filesystem::create_directories(defaultPath);
    }
    catch (...)
    {
    }
    return defaultPath;
}

/*
 * @brief EditorUIManagerクラスの初期化
 *
 * @return なし
 */
void EditorUIManager::Initialize()
{
}

/*
 * @brief EditorUIManagerクラスの更新処理
 *
 * @param game ゲームのインスタンス
 *
 * @return なし
 */
void EditorUIManager::Update(Game* game)
{
    // ImGuiのビューポートの作成
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    // ImGuiのスタイルを設定
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

    // ImGuiのウィンドウフラグを設定
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                                    ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                    ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
                                    ImGuiWindowFlags_MenuBar;

    // ImGuiのウィンドウを作成
    ImGui::Begin("Editor DockSpace", nullptr, window_flags);
    ImGui::PopStyleVar(3);

    // ImGuiのドックスペースを作成
    ImGuiID dockspace_id = ImGui::GetID("MyDockSpace");
    ImGuiDockNodeFlags dockFlags = ImGuiDockNodeFlags_NoSplit | ImGuiDockNodeFlags_NoResize;
    ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockFlags);

    // シーン管理用のUI
    ImGui::Begin("Scene Control");

    // 再生中かどうかを取得
    bool isPlaying = EngineRenderState::GetInstance().IsPlaying();
    // 再生中の場合はSTOPボタンを表示し、停止中の場合はPLAYボタンを表示
    if (isPlaying)
    {
        // Stopボタンの色を設定
        ImGui::PushStyleColor(ImGuiCol_Button, COLOR_STOP_BASE);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, COLOR_STOP_HOVER);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, COLOR_STOP_ACTIVE);
        // Stopボタンが押された場合の処理
        if (ImGui::Button(" [STOP] "))
        {
            EngineRenderState::GetInstance().SetPlaying(false);
            if (OnStopPressed)
                OnStopPressed();
        }
        ImGui::PopStyleColor(3);
    }
    // 再生中でない場合はPLAYボタンを表示
    else
    {
        // Playボタンの色を設定
        ImGui::PushStyleColor(ImGuiCol_Button, COLOR_PLAY_BASE);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, COLOR_PLAY_HOVER);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, COLOR_PLAY_ACTIVE);
        // Playボタンが押された場合の処理
        if (ImGui::Button(" [PLAY] "))
        {
            EngineRenderState::GetInstance().SetPlaying(true);
        }
        ImGui::PopStyleColor(3);
    }

    // シーン切り替え用のUI
    ImGui::SameLine(0.0f, 20.0f);
    ImGui::Text("Scene:");
    ImGui::SameLine();
    // 登録されているシーンのボタンを表示
    for (const auto& scene : RegisteredScenes)
    {
        // シーンボタンが押された場合の処理
        if (ImGui::Button(scene.name.c_str()))
        {
            if (OnSceneChangeRequested)
            {
                OnSceneChangeRequested(scene.id);
            }
        }
        ImGui::SameLine();
    }
    ImGui::End();

    // パネルのフラグを設定
    ImGuiWindowFlags panelFlags = ImGuiWindowFlags_NoCollapse;

    // ゲームビューの作成
    ImGui::Begin("Game View", nullptr, panelFlags);
    // ゲームビューのサイズと位置を取得し、InputManagerを設定
    ImVec2 regionSize = ImGui::GetContentRegionAvail();
    ImVec2 cursorPos = ImGui::GetCursorScreenPos();
    InputManager::GetInstance().SetGameViewRect(cursorPos.x, cursorPos.y, regionSize.x, regionSize.y,
                                                static_cast<float>(game->GetGameScreenWidth()),
                                                static_cast<float>(game->GetGameScreenHeight()));
    // ゲームビューのテクスチャを表示
    if (game->GetGameSRV())
    {
        ImGui::Image((ImTextureID)game->GetGameSRV(), regionSize);
    }
    ImGui::End();

    // 編集用ビューの作成
    ImGui::Begin("Scene View", nullptr, panelFlags);
    // シーンビューのサイズと位置を取得
    ImVec2 scenePos = ImGui::GetCursorScreenPos();
    ImVec2 sceneRegionSize = ImGui::GetContentRegionAvail();
    // シーンビューのテクスチャを表示
    if (game->GetSceneSRV())
    {
        ImGui::Image((ImTextureID)game->GetSceneSRV(), sceneRegionSize);
    }

    // シーンビューがクリックされた場合の処理
    if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        // マウスの位置を取得し、シーンビューの座標に変換
        ImVec2 mousePos = ImGui::GetMousePos();
        float mouseX = mousePos.x - scenePos.x;
        float mouseY = mousePos.y - scenePos.y;

        // クリック位置からピッキング用のレイを作成
        DirectX::XMMATRIX view, proj;
        DirectX::XMFLOAT3 pos;

        // EngineRenderStateがオーバーライドカメラを取得できる場合、ピッキングレイを計算
        if (EngineRenderState::GetInstance().GetOverrideCamera(view, proj, pos))
        {
            // クリック位置からワールド空間のレイを計算
            DirectX::XMVECTOR rayOriginVec =
                DirectX::XMVector3Unproject(DirectX::XMVectorSet(mouseX, mouseY, 0.0f, 0.0f), 0, 0, sceneRegionSize.x,
                                            sceneRegionSize.y, 0.0f, 1.0f, proj, view, DirectX::XMMatrixIdentity());
            DirectX::XMVECTOR rayTargetVec =
                DirectX::XMVector3Unproject(DirectX::XMVectorSet(mouseX, mouseY, 1.0f, 0.0f), 0, 0, sceneRegionSize.x,
                                            sceneRegionSize.y, 0.0f, 1.0f, proj, view, DirectX::XMMatrixIdentity());
            DirectX::XMVECTOR rayDirVec =
                DirectX::XMVector3Normalize(DirectX::XMVectorSubtract(rayTargetVec, rayOriginVec));

            // ピッキングレイをEditorSelectionに設定
            PickingRay ray;
            DirectX::XMStoreFloat3(&ray.origin, rayOriginVec);
            DirectX::XMStoreFloat3(&ray.direction, rayDirVec);
            EditorSelection::GetInstance().SetPickingRay(ray);
        }
    }
    ImGui::End();

    // ヒエラルキーの作成
    ImGui::Begin("Hierarchy", nullptr, panelFlags);
    // 新しいオブジェクトを作成するボタン
    if (ImGui::Button("+ Create Empty Object"))
    {
        // 新しい空のオブジェクトを作成するためのコールバックを呼び出す
        if (OnCreateEmptyObjectRequested)
        {
            OnCreateEmptyObjectRequested();
        }
    }
    ImGui::Separator();

    // 現在選択されているオブジェクトの名前を取得
    const void* currentSelectedOwner = nullptr;
    // 選択されているオブジェクトがある場合
    if (EditorSelection::GetInstance().GetSelectedObject().has_value())
    {
        currentSelectedOwner = EditorSelection::GetInstance().GetSelectedObject()->componentOwner;
    }

    // 選択が有効かどうかを示すフラグ
    bool isSelectionValid = false;

    // ゲームとゲームアプリが存在する場合
    if (game && game->GetGameApp())
    {
        // ゲームからヒエラルキーのオブジェクトを取得
        auto objects = game->GetGameApp()->GetHierarchyObjects();
        const SelectedObjectInfo* nextSelection = nullptr;
        GameObject* pendingDropChild = nullptr;
        GameObject* pendingDropParent = nullptr;
        // オブジェクトが存在しない場合
        if (objects.empty())
        {
            ImGui::Text("No objects in this scene.");
        }
        else
        {
            // 親子階層を再帰的にツリー描画するラムダ関数
            std::function<void(GameObject*, const std::vector<SelectedObjectInfo>&)> DrawObjectTree =
                [&](GameObject* obj, const std::vector<SelectedObjectInfo>& allInfos)
            {
                if (!obj)
                    return;

                // 対応する SelectedObjectInfo を探す
                auto it = std::find_if(allInfos.begin(), allInfos.end(),
                                       [obj](const SelectedObjectInfo& info) { return info.componentOwner == obj; });

                if (it == allInfos.end())
                    return;
                const auto& objInfo = *it;

                // 各ノードを一意に識別するためのIDをPush
                ImGui::PushID(obj);

                bool isSelected = (currentSelectedOwner == objInfo.componentOwner);

                // 子要素の有無を確認
                const auto& children = obj->GetChildren();
                bool hasChildren = !children.empty();

                // ツリーノードのフラグ設定
                ImGuiTreeNodeFlags nodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
                if (isSelected)
                {
                    nodeFlags |= ImGuiTreeNodeFlags_Selected;
                }
                if (!hasChildren)
                {
                    nodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
                }

                // ツリーノードとして描画
                bool nodeOpen = ImGui::TreeNodeEx(objInfo.name.c_str(), nodeFlags);

                // クリックされたときの選択処理
                if (ImGui::IsItemClicked())
                {
                    nextSelection = &objInfo;
                    if (auto* camera = game->GetEditorCamera())
                    {
                        camera->FocusOn(obj->GetWorldPosition());
                    }
                }
                else if (!nextSelection && isSelected)
                {
                    nextSelection = &objInfo;
                }

                // --- ① ドラッグ元（このオブジェクトをドラッグ可能にする） ---
                GameObject* dragObjPtr = obj;
                if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
                {
                    ImGui::SetDragDropPayload("HIERARCHY_NODE", &dragObjPtr, sizeof(GameObject*));
                    ImGui::Text("Move: %s", objInfo.name.c_str());
                    ImGui::EndDragDropSource();
                }

                // --- ② ドロップ先（このオブジェクトの上でドロップされたら子にする） ---
                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_NODE"))
                    {
                        if (payload->Data && payload->DataSize == sizeof(GameObject*))
                        {
                            GameObject* droppedObj = *static_cast<GameObject**>(payload->Data);

                            // 自分自身・循環参照・既に同親の場合はスキップ
                            if (droppedObj && droppedObj != obj && droppedObj->GetParent() != obj &&
                                !IsAncestorOf(droppedObj, obj))
                            {
                                pendingDropChild = droppedObj;
                                pendingDropParent = obj;
                            }
                        }
                    }
                    ImGui::EndDragDropTarget();
                }

                // 子要素があり、かつノードが開いている場合のみ、再帰的に描画して TreePop を呼ぶ
                if (hasChildren && nodeOpen)
                {
                    for (const auto& child : children)
                    {
                        DrawObjectTree(child.get(), allInfos);
                    }
                    ImGui::TreePop();
                }

                // PushIDに対応するPopIDを確実に呼ぶ
                ImGui::PopID();
            };

            // ルートレベル（親がいないオブジェクト）から順にツリーを描画
            for (const auto& objInfo : objects)
            {
                GameObject* objPtr = dynamic_cast<GameObject*>(objInfo.componentOwner);
                if (objPtr && objPtr->GetParent() == nullptr)
                {
                    DrawObjectTree(objPtr, objects);
                }
            }

            // 親子関係の付け替えを所有権を管理しているゲーム側に委譲する
            if (pendingDropChild && pendingDropParent)
            {
                if (OnReparentObjectRequested)
                {
                    OnReparentObjectRequested(pendingDropChild, pendingDropParent);
                }
            }

            // 選択されたオブジェクトがある場合
            if (nextSelection)
            {
                EditorSelection::GetInstance().SetSelectedObject(*nextSelection);
                isSelectionValid = true;
            }
        }
    }
    // ゲームまたはゲームアプリが存在しない場合
    else
    {
        // ゲームが存在しない場合、ヒエラルキーにメッセージを表示
        ImGui::Text("Scene Objects:");
    }

    // Hierarchyの空きスペースへのドラッグドロップ受け取り処理（残り領域全体を対象にする）
    const ImVec2 availSpace = ImGui::GetContentRegionAvail();
    ImGui::Dummy(ImVec2(std::max(1.0f, availSpace.x), std::max(100.0f, availSpace.y)));
    // ドラッグドロップのターゲットとして受け入れる
    if (ImGui::BeginDragDropTarget())
    {
        // ドロップされたペイロードがパスの場合の処理
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
        {
            // ドロップされたパスを取得し
            const char* pathStr = (const char*)payload->Data;
            std::filesystem::path droppedPath(pathStr);
            // 拡張子がjsonの場合
            if (droppedPath.extension() == ".json")
            {
                // プレハブ名を取得
                std::string prefabName = droppedPath.stem().string();
                // エンジンから直接GameManagerを呼ばず、コールバックでゲーム側に伝える
                if (OnPrefabDroppedRequested)
                {
                    OnPrefabDroppedRequested(prefabName);
                }
            }
        }

        // ヒエラルキーノードが空きスペースにドロップされた場合はルートへ戻す
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_NODE"))
        {
            if (payload->Data && payload->DataSize == sizeof(GameObject*))
            {
                GameObject* droppedObj = *static_cast<GameObject**>(payload->Data);
                if (droppedObj && droppedObj->GetParent() != nullptr && OnReparentObjectRequested)
                {
                    OnReparentObjectRequested(droppedObj, nullptr);
                }
            }
        }
        ImGui::EndDragDropTarget();
    }
    ImGui::End();

    // インスペクタの作成
    ImGui::Begin("Inspector", nullptr, panelFlags);

    // 選択されているオブジェクトの名前と状態、位置、向きを保持する変数
    static const void* s_lastSelectedOwner = nullptr;
    static GameObject* s_lastParent = nullptr;
    static bool s_lastIsPlaying = false;
    static float s_editPos[3] = {0.0f, 0.0f, 0.0f};
    static float s_editRot[3] = {0.0f, 0.0f, 0.0f};

    // 選択されているオブジェクトの情報を取得
    const auto& selectedObj = EditorSelection::GetInstance().GetSelectedObject();
    isPlaying = EngineRenderState::GetInstance().IsPlaying();

    // 選択されているオブジェクトが存在し、選択が有効な場合の処理
    if (selectedObj.has_value() && isSelectionValid)
    {
        GameObject* selectedGo = dynamic_cast<GameObject*>(selectedObj->componentOwner);
        GameObject* currentParent = selectedGo ? selectedGo->GetParent() : nullptr;

        // 実体ポインタで選択変更を判定する
        bool selectionChanged = (selectedObj->componentOwner != s_lastSelectedOwner);
        bool justStopped = (s_lastIsPlaying && !isPlaying);
        bool parentChanged = (currentParent != s_lastParent);

        // 選択が変わった場合か再生中から停止中に変わった場合
        if (selectionChanged || justStopped || parentChanged || isPlaying)
        {
            // 選択されたオブジェクトの名前と位置、向きを保持する
            s_lastSelectedOwner = selectedObj->componentOwner;
            s_lastParent = currentParent;
            if (selectedGo)
            {
                auto pos = selectedGo->GetPosition();
                s_editPos[0] = pos.x;
                s_editPos[1] = pos.y;
                s_editPos[2] = pos.z;

                // オブジェクトが持っている現在の向きをバーの初期値として取得する
                auto rot = selectedGo->GetRotation();
                s_editRot[0] = DirectX::XMConvertToDegrees(rot.x);
                s_editRot[1] = DirectX::XMConvertToDegrees(rot.y);
                s_editRot[2] = DirectX::XMConvertToDegrees(rot.z);
            }
            else
            {
                s_editPos[0] = selectedObj->position.x;
                s_editPos[1] = selectedObj->position.y;
                s_editPos[2] = selectedObj->position.z;
            }
        }

        // 選択オブジェクトが変わった時だけバッファに名前をコピーするための静的変数
        static char nameBuf[256] = "";
        static std::string lastTrackedObjName = "";

        // 選択オブジェクトが切り替わった場合、または名前が変わった場合はバッファを同期
        if (selectedObj->name != lastTrackedObjName || selectionChanged)
        {
            strcpy_s(nameBuf, sizeof(nameBuf), selectedObj->name.c_str());
            lastTrackedObjName = selectedObj->name;
        }

        // 名前を編集するためのInputTextを表示
        if (ImGui::InputText("Name", nameBuf, sizeof(nameBuf)))
        {
            // 入力中にリアルタイムで名前を更新
            if (selectedObj->setName)
            {
                selectedObj->setName(nameBuf);
                lastTrackedObjName = nameBuf;
            }
        }

        // 選択されたオブジェクトの位置を編集するためのバーを表示
        bool canEditPos = static_cast<bool>(selectedObj->setPosition);
        bool posChanged = ImGui::DragFloat3("Position", s_editPos, 0.05f);

        // 位置が変更され、再生中でなく、編集可能な場合、setPositionを呼び出す
        if (posChanged && !isPlaying && canEditPos)
        {
            selectedObj->setPosition(DirectX::XMFLOAT3(s_editPos[0], s_editPos[1], s_editPos[2]));
        }

        // 選択されたオブジェクトの向きを編集するためのバーを表示
        bool canEditRot = static_cast<bool>(selectedObj->setRotation);
        bool rotChanged = ImGui::DragFloat3("Rotation", s_editRot, 0.5f); // 角度調整用

        // 向きが変更され、再生中でなく、編集可能な場合、setRotationを呼び出す
        if (rotChanged && !isPlaying && canEditRot)
        {
            DirectX::XMFLOAT3 radRot;
            radRot.x = DirectX::XMConvertToRadians(s_editRot[0]);
            radRot.y = DirectX::XMConvertToRadians(s_editRot[1]);
            radRot.z = DirectX::XMConvertToRadians(s_editRot[2]);
            selectedObj->setRotation(radRot);
        }

        // 再生中の場合、編集や保存ができないことを表示
        if (isPlaying)
        {
            ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Cannot edit or save during Play mode");
        }
        // 編集可能でない場合、位置編集が出来ないことを表示
        else if (!canEditPos)
        {
            ImGui::TextDisabled("Transform editing is not supported");
        }
        // 保存ボタンの設定
        bool canSave = !isPlaying && static_cast<bool>(selectedObj->saveToFile);
        ImGui::BeginDisabled(!canSave);
        if (ImGui::Button("Save to MapConfig.json"))
        {
            selectedObj->saveToFile();
        }
        ImGui::EndDisabled();

        // 削除ボタンの設定
        ImGui::SameLine();
        bool canDelete = !isPlaying && static_cast<bool>(selectedObj->deleteObject);
        bool isDeleted = false;

        // 削除ボタンの色を設定
        ImGui::BeginDisabled(!canDelete);
        ImGui::PushStyleColor(ImGuiCol_Button, COLOR_STOP_BASE);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, COLOR_STOP_HOVER);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, COLOR_STOP_ACTIVE);
        // 削除ボタンが押された場合の処理
        if (ImGui::Button("Delete Object"))
        {
            selectedObj->deleteObject();
            isDeleted = true;
        }
        ImGui::PopStyleColor(3);
        ImGui::EndDisabled();

        // コンポーネントの表示と操作
        if (!isDeleted && selectedObj->componentOwner)
        {
            // コンポーネントのセクションを表示
            ImGui::Separator();
            ImGui::Text("Components");

            // 削除リクエストの型名を保持する変数
            const char* removeRequestType = nullptr;

            // コンポーネントの一覧を表示
            for (auto& comp : selectedObj->componentOwner->GetAllComponents())
            {
                // コンポーネントのIDをプッシュする
                ImGui::PushID(comp.get());
                ImGui::Text("%s", comp->GetTypeName());

                // コンポーネントのインスペクタを描画するが、再生中は無効化する
                ImGui::BeginDisabled(isPlaying);
                comp->DrawInspector();
                ImGui::EndDisabled();

                // 再生中はRemoveボタンを無効化する
                if (!isPlaying && ImGui::SmallButton("Remove"))
                {
                    removeRequestType = comp->GetTypeName();
                }

                ImGui::Separator();
                ImGui::PopID();
            }
            // 再生中でない場合
            if (!isPlaying)
            {
                // プレハブとして保存するボタンが押された場合の処理
                if (ImGui::Button("Save as Prefab", ImVec2(-1, 0)))
                {
                    // 選択されたオブジェクトの名前を取得し、空の場合はデフォルト名を設定
                    std::string saveName = selectedObj->name;
                    if (saveName.empty())
                        saveName = "NewPrefab";

                    // プレハブの保存先ディレクトリを取得し、保存パスを作成
                    std::filesystem::path saveDir = GetPrefabDirectory();
                    std::filesystem::path savePath = saveDir / (saveName + ".json");
                    const bool saved =
                        PrefabManager::GetInstance().SavePrefab(selectedObj->componentOwner, savePath.string());

                    std::string msg = saved ? ("[PrefabSave] OK: " + savePath.lexically_normal().string() + "\n")
                                            : ("[PrefabSave] FAILED: " + savePath.lexically_normal().string() + "\n");
                    OutputDebugStringA(msg.c_str());
                }
                // コンポーネントを追加するボタンが押された場合の処理
                if (ImGui::Button("Add Component"))
                {
                    ImGui::OpenPopup("AddComponentPopup");
                }

                // コンポーネント追加のポップアップを表示
                if (ImGui::BeginPopup("AddComponentPopup"))
                {
                    // コンポーネントが描画されたかどうかを示すフラグと、既存のコンポーネントがあるかどうかを示すフラグ
                    bool itemDrawn = false;
                    bool hasComp = false;

                    // PrefabManagerから登録されているコンポーネントの名前を取得し、ループで表示
                    for (const auto& compName : PrefabManager::GetInstance().GetRegisteredComponentNames())
                    {
                        hasComp = false;
                        // すでに追加されているコンポーネントかどうかをチェック
                        for (const auto& existingComp : selectedObj->componentOwner->GetAllComponents())
                        {
                            // すでに追加されている場合、hasCompをtrueに設定してループを抜ける
                            if (compName == existingComp->GetTypeName())
                            {
                                hasComp = true;
                                break;
                            }
                        }

                        // Box Colliderは複数追加できるようにする
                        if (compName == "Box Collider")
                        {
                            hasComp = false;
                        }

                        // 追加されていないコンポーネントの場合、Selectableとして表示
                        if (!hasComp)
                        {
                            // コンポーネント名を表示し、選択された場合は新しいコンポーネントを作成して追加
                            if (ImGui::Selectable(compName.c_str()))
                            {
                                // PrefabManagerを使ってコンポーネントを動的に生成する
                                auto newComp = PrefabManager::GetInstance().CreateComponentByName(compName);
                                if (newComp)
                                {
                                    selectedObj->componentOwner->AddComponent(std::move(newComp));
                                }
                            }
                            itemDrawn = true;
                        }
                    }
                    // 追加可能なコンポーネントがない場合、メッセージを表示
                    if (!itemDrawn)
                    {
                        ImGui::TextDisabled("No components available");
                    }
                    ImGui::EndPopup();
                }
            }
            // コンポーネントの削除リクエストがある場合、対応するコンポーネントを削除
            if (removeRequestType)
            {
                // 文字列に変換して、削除するコンポーネントの型名を取得
                std::string req(removeRequestType);
                if (req == "Sphere Collider")
                {
                    selectedObj->componentOwner->RemoveComponent<SphereColliderComponent>();
                }
                // 削除リクエストがある場合、対応するコンポーネントを削除
                else if (req == "RigidBody")
                {
                    selectedObj->componentOwner->RemoveComponent<RigidBodyComponent>();
                }
            }
        }
    }
    // 選択されているオブジェクトが存在しない場合、メッセージを表示
    else
    {
        s_lastSelectedOwner = nullptr;
        s_lastParent = nullptr;
        ImGui::Text("No object selected.");
    }

    // 再生中の状態を保持する
    s_lastIsPlaying = isPlaying;
    ImGui::End();

    // アセットブラウザの作成
    ImGui::Begin("Asset Browser", nullptr, panelFlags);

    // プレハブのルートディレクトリと現在のディレクトリを保持する変数
    static std::filesystem::path rootPath = GetPrefabDirectory();
    static std::filesystem::path currentPath = rootPath;
    // 現在のディレクトリが存在しない場合、ルートディレクトリに戻す
    if (!std::filesystem::exists(currentPath))
    {
        currentPath = rootPath;
    }
    // Backボタンが押された場合、親ディレクトリに戻る
    if (ImGui::Button("<- Back") && currentPath != rootPath && currentPath.has_parent_path())
    {
        currentPath = currentPath.parent_path();
    }
    ImGui::SameLine();

    // 現在のディレクトリのパスを表示する
    std::string displayPath = currentPath.string();
    size_t rootPos = displayPath.find(rootPath.filename().string());
    if (rootPos != std::string::npos)
    {
        displayPath = displayPath.substr(rootPos);
    }
    ImGui::Text("%s", displayPath.c_str());
    ImGui::Separator();

    // アセットブラウザのグリッド表示の設定
    float cellSize = ASSET_THUMBNAIL_SIZE + ASSET_CELL_PADDING;
    float panelWidth = ImGui::GetContentRegionAvail().x;
    int columnCount = std::max(1, static_cast<int>(panelWidth / cellSize));

    // アセットブラウザのグリッド表示を作成
    if (ImGui::BeginTable("AssetBrowserGrid", columnCount))
    {
        // ディレクトリ内のファイルとフォルダを表示
        for (const auto& entry : std::filesystem::directory_iterator(currentPath))
        {
            // ファイル名を取得し、隠しファイルはスキップ
            const auto& path = entry.path();
            std::string filenameString = path.filename().string();

            // 隠しファイルやドットで始まるファイルはスキップ
            if (filenameString.empty() || filenameString[0] == '.')
                continue;

            // 次の列に移動
            ImGui::TableNextColumn();
            ImGui::PushID(filenameString.c_str());

            // ディレクトリかどうかを判定
            bool isDir = entry.is_directory();

            // ディレクトリとファイルでボタンの色を変える
            if (isDir)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, COLOR_DIR_BASE);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, COLOR_DIR_HOVER);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, COLOR_DIR_ACTIVE);
            }
            else
            {
                ImGui::PushStyleColor(ImGuiCol_Button, COLOR_FILE_BASE);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, COLOR_FILE_HOVER);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, COLOR_FILE_ACTIVE);
            }

            // ボタンのラベルを設定する
            // ディレクトリの場合はDIR、ファイルの場合は拡張子を表示
            std::string buttonLabel = isDir ? "[ DIR ]" : path.extension().string();
            if (buttonLabel.empty())
            {
                buttonLabel = "FILE";
            }
            // ボタンが押された場合の処理
            if (ImGui::Button(buttonLabel.c_str(), ImVec2(ASSET_THUMBNAIL_SIZE, ASSET_THUMBNAIL_SIZE)))
            {
                // ディレクトリの場合はそのディレクトリに移動
                if (isDir)
                {
                    currentPath /= path.filename();
                }
            }
            ImGui::PopStyleColor(3);

            // ドラッグアンドドロップのソースとして設定する
            if (!isDir && ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
            {
                // ドラッグ中のペイロードとしてASSET_PATHを設定し、パスを渡す
                std::string itemPath = path.string();
                ImGui::SetDragDropPayload("ASSET_PATH", itemPath.c_str(), itemPath.size() + 1);
                ImGui::Text("Drag: %s", filenameString.c_str());
                ImGui::EndDragDropSource();
            }
            // ファイル名を折り返して表示する
            ImGui::TextWrapped("%s", filenameString.c_str());
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::End();
    ImGui::End();
}