#include "pch.h"
#include "EditorObjectUtils.h"
#include "Engine/Component/SphereColliderComponent.h"
#include <algorithm>
#include <cfloat>

namespace EditorObjectUtils
{
    void CollectHierarchy(std::vector<std::unique_ptr<GameObject>>& objects,
        std::vector<SelectedObjectInfo>& outResult,
        const std::function<void()>& onSaveRequested)
    {
        for (auto& objPtr_ : objects)
        {
            GameObject* objPtr = objPtr_.get();

            SelectedObjectInfo info;
            std::string objName = objPtr->GetName();
            if (objName.empty())
                objName = "Unnamed Object";

            info.name = objName;
            info.position = objPtr->GetPosition();
            info.setPosition = [objPtr](const DirectX::XMFLOAT3& pos)
                { objPtr->SetPosition(DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z)); };
            info.componentOwner = objPtr;
            info.setName = [objPtr](const std::string& newName) { objPtr->SetName(newName); };

            if (onSaveRequested)
                info.saveToFile = onSaveRequested;

            // 削除処理は、渡されたobjectsベクタ自体から該当オブジェクトを取り除く(汎用的な実装)
            info.deleteObject = [&objects, objPtr, onSaveRequested]()
                {
                    objects.erase(std::remove_if(objects.begin(), objects.end(),
                        [objPtr](const std::unique_ptr<GameObject>& p)
                        { return p.get() == objPtr; }),
                        objects.end());

                    if (onSaveRequested)
                        onSaveRequested();
                };

            outResult.push_back(info);
        }
    }

    std::unique_ptr<GameObject> CreateEmptyGameObject(const std::string& name)
    {
        auto newObj = std::make_unique<GameObject>(name);
        newObj->SetName(name);
        return newObj;
    }

    bool RaycastGameObjects(const std::vector<std::unique_ptr<GameObject>>& objects,
        const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& dir,
        float& outDist, std::string& outName, DirectX::XMFLOAT3& outPos)
    {
        DirectX::XMVECTOR origVec = DirectX::XMLoadFloat3(&origin);
        DirectX::XMVECTOR dirVec = DirectX::XMLoadFloat3(&dir);
        float closestDist = FLT_MAX;
        bool hasHit = false;

        for (const auto& obj : objects)
        {
            auto* collider = obj->GetComponent<SphereColliderComponent>();
            if (collider && collider->enabled)
            {
                float dist = 0.0f;
                DirectX::BoundingSphere sphere = collider->GetWorldSphere(obj->GetPosition());

                if (sphere.Intersects(origVec, dirVec, dist))
                {
                    if (dist < closestDist)
                    {
                        closestDist = dist;
                        outName = obj->GetName();
                        outPos = sphere.Center;
                        hasHit = true;
                    }
                }
            }
        }

        if (hasHit)
            outDist = closestDist;

        return hasHit;
    }
}