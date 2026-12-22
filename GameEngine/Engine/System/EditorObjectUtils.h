#pragma once
#include "../GameEngine/EditorSelection.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include <vector>
#include <memory>
#include <string>
#include <functional>
#include <DirectXMath.h>

// エディタ用のオブジェクト操作や変換などをまとめたユーティリティ関数群
namespace EditorObjectUtils
{
    // GameObjectのリストをエディタUI表示用のSelectedObjectInfoに変換する
    void CollectHierarchy(std::vector<std::unique_ptr<GameObject>>& objects, std::vector<SelectedObjectInfo>& outResult,
                          const std::function<void()>& onSaveRequested = nullptr);
    void CollectHierarchy(std::vector<std::shared_ptr<GameObject>>& objects, std::vector<SelectedObjectInfo>& outResult,
                          const std::function<void()>& onSaveRequested = nullptr);

    // 名前を指定して空のGameObjectを作成する
    std::unique_ptr<GameObject> CreateEmptyGameObject(const std::string& name);

    // 画面クリックのレイと各GameObjectのSphereColliderの当たり判定を行い、当たったオブジェクトを返す
    bool RaycastGameObjects(const std::vector<std::unique_ptr<GameObject>>& objects, const DirectX::XMFLOAT3& origin,
                            const DirectX::XMFLOAT3& dir, float& outDist, std::string& outName,
                            DirectX::XMFLOAT3& outPos);
    bool RaycastGameObjects(const std::vector<std::shared_ptr<GameObject>>& objects, const DirectX::XMFLOAT3& origin,
                            const DirectX::XMFLOAT3& dir, float& outDist, std::string& outName,
                            DirectX::XMFLOAT3& outPos);

    // オブジェクトとその子要素を再帰的に走査し、エディタ用のリストを生成する
    void AddObjectToHierarchy(GameObject* objPtr, std::vector<SelectedObjectInfo>& result,
                              const std::function<void()>& onSave, const std::function<void(GameObject*)>& onDelete);
}