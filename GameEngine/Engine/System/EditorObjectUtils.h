#pragma once
#include "../GameEngine/EditorSelection.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include <vector>
#include <memory>
#include <string>
#include <functional>
#include <DirectXMath.h>

// Hierarchy/Inspector/Raycastが必要とする、GameObjectのリストに対する汎用操作をまとめたもの。
namespace EditorObjectUtils
{
    // GameObjectのリストをSelectedObjectInfoに変換してoutResultへ追加する。
    void CollectHierarchy(std::vector<std::unique_ptr<GameObject>>& objects,
        std::vector<SelectedObjectInfo>& outResult,
        const std::function<void()>& onSaveRequested = nullptr);

    // 名前付きの空GameObjectを作る
    std::unique_ptr<GameObject> CreateEmptyGameObject(const std::string& name);

    // レイと各GameObjectのSphereColliderを当たり判定する。
    bool RaycastGameObjects(const std::vector<std::unique_ptr<GameObject>>& objects,
        const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& dir,
        float& outDist, std::string& outName, DirectX::XMFLOAT3& outPos);
}