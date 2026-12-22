#include "pch.h"
#include "EditorObjectUtils.h"
#include "Engine/Component/SphereColliderComponent.h"
#include "Engine/Component/BoxColliderComponent.h"
#include <algorithm>
#include <cfloat>
#include <utility>

namespace
{
    // オブジェクト名が設定されていない場合に使用するデフォルト名
    const std::string DEFAULT_OBJECT_NAME = "Unnamed Object";

    // GameObjectから共通のSelectedObjectInfoを構築するヘルパー関数
    SelectedObjectInfo CreateSelectedObjectInfo(GameObject* objPtr, const std::function<void()>& onSave)
    {
        // UIに表示するための情報を格納する構造体を準備
        SelectedObjectInfo info;

        // オブジェクトの名前を取得し、空ならデフォルト名を割り当てる
        const std::string& objName = objPtr->GetName();
        info.name = objName.empty() ? DEFAULT_OBJECT_NAME : objName;

        // 基本情報を構造体にセット
        info.position = objPtr->GetPosition();

        // UIのインスペクタから位置が変更されたときのコールバック
        info.setPosition = [objPtr](const DirectX::XMFLOAT3& pos)
        { objPtr->SetPosition(DirectX::SimpleMath::Vector3(pos.x, pos.y, pos.z)); };

        // UIのインスペクタから回転が変更されたときのコールバック
        info.setRotation = [objPtr](const DirectX::XMFLOAT3& rot)
        { objPtr->SetRotation(DirectX::SimpleMath::Vector3(rot.x, rot.y, rot.z)); };

        // コンポーネントを所有するオブジェクトのポインタを保持
        info.componentOwner = objPtr;

        // インスペクタから名前が変更されたときに呼ばれるコールバックを設定
        info.setName = [objPtr](const std::string& newName) { objPtr->SetName(newName); };

        // セーブ処理のコールバックを設定
        info.saveToFile = onSave;

        return info;
    }

    template <typename TPtr>
    void CollectHierarchyImpl(std::vector<TPtr>& objects, std::vector<SelectedObjectInfo>& outResult,
                              const std::function<void()>& onSaveRequested)
    {
        outResult.reserve(outResult.size() + objects.size());

        // 渡されたすべてのGameObjectにループ処理を行う
        for (auto& objPtr_ : objects)
        {
            // 生ポインタを取得
            GameObject* objPtr = objPtr_.get();
            if (!objPtr || objPtr->GetParent() != nullptr)
                continue;

            // 基本情報と共通コールバックを構築
            SelectedObjectInfo info = CreateSelectedObjectInfo(objPtr, onSaveRequested);

            // UIから削除ボタンが押された時の削除コールバックの実装
            info.deleteObject = [&objects, objPtr, onSaveRequested]()
            {
                // 渡されたリストからオブジェクトを検索・削除する
                objects.erase(std::remove_if(objects.begin(), objects.end(),
                                             [objPtr](const TPtr& p) { return p.get() == objPtr; }),
                              objects.end());

                // オブジェクトが削除されたため、状態をファイルにセーブする
                if (onSaveRequested)
                    onSaveRequested();
            };

            // 構築した情報を結果リストの末尾に追加する
            outResult.push_back(std::move(info));
        }
    }

    template <typename TPtr>
    bool RaycastGameObjectsImpl(const std::vector<TPtr>& objects, const DirectX::XMFLOAT3& origin,
                                const DirectX::XMFLOAT3& dir, float& outDist, std::string& outName,
                                DirectX::XMFLOAT3& outPos)
    {
        if (objects.empty())
            return false;

        // 計算用にレイの開始点と方向をXMVECTOR型にロードする
        DirectX::XMVECTOR origVec = DirectX::XMLoadFloat3(&origin);
        DirectX::XMVECTOR dirVec = DirectX::XMLoadFloat3(&dir);

        // 最も手前にあるオブジェクトの距離を記録するための変数
        float closestDist = FLT_MAX;
        // 少なくとも1つのオブジェクトに衝突したかどうかのフラグ
        bool hasHit = false;

        auto raycastRecursive = [&](auto&& self, GameObject* obj) -> void
        {
            if (!obj)
                return;

            const auto worldMat = obj->GetWorldMatrix();

            for (const auto& comp : obj->GetAllComponents())
            {
                if (auto* collider = dynamic_cast<SphereColliderComponent*>(comp.get()))
                {
                    if (!collider->enabled)
                        continue;

                    // 交差した距離を受け取る変数
                    float dist = 0.0f;
                    // コライダーからワールド空間における境界球を取得
                    DirectX::BoundingSphere sphere = collider->GetWorldSphere(worldMat);

                    // レイと境界球が交差しているか判定
                    if (sphere.Intersects(origVec, dirVec, dist) && dist < closestDist)
                    {
                        // 最短距離を更新
                        closestDist = dist;
                        // 衝突したオブジェクトの名前を記録
                        outName = obj->GetName();
                        // 衝突位置を記録
                        outPos = sphere.Center;
                        // 衝突フラグを立てる
                        hasHit = true;
                    }
                }
                else if (auto* boxCollider = dynamic_cast<BoxColliderComponent*>(comp.get()))
                {
                    if (!boxCollider->enabled)
                        continue;

                    float dist = 0.0f;
                    DirectX::BoundingOrientedBox obb = boxCollider->GetWorldOBB(worldMat);

                    if (obb.Intersects(origVec, dirVec, dist) && dist < closestDist)
                    {
                        closestDist = dist;
                        outName = obj->GetName();
                        outPos = obb.Center;
                        hasHit = true;
                    }
                }
            }

            for (const auto& child : obj->GetChildren())
            {
                self(self, child.get());
            }
        };

        // すべてのGameObjectに対してループ判定を行う
        for (const auto& obj : objects)
        {
            if (!obj || obj->GetParent() != nullptr)
                continue;

            raycastRecursive(raycastRecursive, obj.get());
        }

        // 衝突したものがあれば、その最短距離を出力変数にセット
        if (hasHit)
            outDist = closestDist;

        // 衝突の有無を返す
        return hasHit;
    }
}

namespace EditorObjectUtils
{
    /*
     * @brief GameObjectのリストをエディタUI表示用のSelectedObjectInfoに変換する
     *
     * @param objects 対象となるGameObjectの配列
     * @param outResult 変換結果を格納する配列
     * @param onSaveRequested セーブ要求時のコールバック
     *
     * @return なし
     */
    void CollectHierarchy(std::vector<std::unique_ptr<GameObject>>& objects, std::vector<SelectedObjectInfo>& outResult,
                          const std::function<void()>& onSaveRequested)
    {
        CollectHierarchyImpl(objects, outResult, onSaveRequested);
    }

    void CollectHierarchy(std::vector<std::shared_ptr<GameObject>>& objects, std::vector<SelectedObjectInfo>& outResult,
                          const std::function<void()>& onSaveRequested)
    {
        CollectHierarchyImpl(objects, outResult, onSaveRequested);
    }

    /*
     * @brief 名前を指定して空のGameObjectを作成する
     *
     * @param name オブジェクトの名前
     *
     * @return 生成された空のGameObjectのユニークポインタ
     */
    std::unique_ptr<GameObject> CreateEmptyGameObject(const std::string& name)
    {
        // 指定された名前でGameObjectをインスタンス化
        auto newObj = std::make_unique<GameObject>(name);
        // 作成したオブジェクトのユニークポインタを返す
        return newObj;
    }

    /*
     * @brief レイと各GameObjectのSphereColliderの当たり判定を行う
     *
     * @param objects 判定対象のGameObjectリスト
     * @param origin レイの開始点
     * @param dir レイの方向
     * @param outDist 当たった場所までの距離
     * @param outName 当たったオブジェクト名
     * @param outPos 当たった座標
     *
     * @return 衝突したオブジェクトがあればtrue、なければfalse
     */
    bool RaycastGameObjects(const std::vector<std::unique_ptr<GameObject>>& objects, const DirectX::XMFLOAT3& origin,
                            const DirectX::XMFLOAT3& dir, float& outDist, std::string& outName,
                            DirectX::XMFLOAT3& outPos)
    {
        return RaycastGameObjectsImpl(objects, origin, dir, outDist, outName, outPos);
    }

    bool RaycastGameObjects(const std::vector<std::shared_ptr<GameObject>>& objects, const DirectX::XMFLOAT3& origin,
                            const DirectX::XMFLOAT3& dir, float& outDist, std::string& outName,
                            DirectX::XMFLOAT3& outPos)
    {
        return RaycastGameObjectsImpl(objects, origin, dir, outDist, outName, outPos);
    }

    /*
     * @brief オブジェクトとその子要素を再帰的に走査し、エディタ用のリストを生成する
     *
     * @param objPtr 起点となるGameObjectのポインタ
     * @param result 結果を格納するSelectedObjectInfoの配列
     * @param onSave セーブ要求時のコールバック
     * @param onDelete 削除要求時のコールバック
     *
     * @return なし
     */
    void AddObjectToHierarchy(GameObject* objPtr, std::vector<SelectedObjectInfo>& result,
                              const std::function<void()>& onSave, const std::function<void(GameObject*)>& onDelete)
    {
        // ポインタがnullの場合は処理をスキップ
        if (!objPtr)
            return;

        // インスペクタやヒエラルキーに表示する用の情報を構築
        SelectedObjectInfo info = CreateSelectedObjectInfo(objPtr, onSave);

        // 削除処理のコールバックは、対象のオブジェクトポインタを渡して実行するようラップする
        info.deleteObject = [onDelete, objPtr]()
        {
            if (onDelete)
                onDelete(objPtr);
        };

        // 構築したこのオブジェクトの情報を結果リストにプッシュ
        result.push_back(std::move(info));

        // 子要素のリストを取得してループ
        for (const auto& child : objPtr->GetChildren())
        {
            // 子要素の情報もリストに追加する
            AddObjectToHierarchy(child.get(), result, onSave, onDelete);
        }
    }
}