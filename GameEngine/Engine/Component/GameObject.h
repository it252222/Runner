#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <memory>
#include <utility>
#include <DirectXMath.h>
#include <SimpleMath.h>
#include <nlohmann/json.hpp>
#include "../GameEngine/Engine/Component/ComponentOwner.h"

class ICollisionSource;
class PrefabManager;

// すべてのゲーム内オブジェクトの共通基底クラス
class GameObject : public ComponentOwner, public std::enable_shared_from_this<GameObject>
{
public:
    // コンストラクタ
    explicit GameObject(const std::string& name) : m_name(name)
    {
    }

    virtual ~GameObject() = default;

    /*
     * @brief コンポーネントおよび配下の子オブジェクトの更新処理
     *
     * @param dt デルタタイム
     * @param collisionSource 当たり判定のソース
     */
    virtual void Update(float dt, const ICollisionSource* collisionSource)
    {
        // 自身のコンポーネントを更新
        for (auto& comp : GetAllComponents())
        {
            comp->Update(dt, this, collisionSource);
        }

        // 途中で階層が変わっても安全に回せるようコピーで反復
        auto childrenCopy = m_children;

        // 子オブジェクトの更新を再帰的に伝播
        for (auto& child : childrenCopy)
        {
            if (child && child->m_parent == this)
            {
                child->Update(dt, collisionSource);
            }
        }
    }

    /*
     * @brief コンポーネントおよび配下の子オブジェクトの描画処理
     *
     * @param context ゲームコンテキスト
     * @param cameraPos カメラのワールド座標
     * @param view ビュー行列
     * @param proj 射影行列
     * @param showHitboxes 当たり判定の可視化を行うかどうか
     */
    virtual void Render(GameContext& context, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                        DirectX::CXMMATRIX proj, bool showHitboxes = false)
    {
        // 自身のコンポーネントを描画
        for (auto& comp : GetAllComponents())
        {
            comp->Render(context, cameraPos, view, proj, this, showHitboxes);
        }

        // 途中で階層が変わっても安全に回せるようコピーで反復
        auto childrenCopy = m_children;

        // 子オブジェクトの描画を再帰的に伝播
        for (auto& child : childrenCopy)
        {
            if (child && child->m_parent == this)
            {
                child->Render(context, cameraPos, view, proj, showHitboxes);
            }
        }
    }

    /*
     * @brief オブジェクト名のアクセサ
     *
     * @return オブジェクト名の参照
     */
    const std::string& GetName() const
    {
        return m_name;
    }

    /*
     * @brief オブジェクト名のセッタ
     *
     * @param name オブジェクト名
     */
    void SetName(const std::string& name)
    {
        m_name = name;
    }

    /*
     * @brief 位置のアクセサ
     *
     * @return 位置の参照
     */
    DirectX::SimpleMath::Vector3 GetPosition() const
    {
        return m_position;
    }
    virtual void SetPosition(const DirectX::SimpleMath::Vector3& pos)
    {
        m_position = pos;
    }

    /*
     * @brief 回転のアクセサ
     *
     * @return 回転の参照
     */
    DirectX::SimpleMath::Vector3 GetRotation() const
    {
        return m_rotation;
    }
    /*
     * @brief 回転のセッタ
     *
     * @param rot 回転の値
     */
    virtual void SetRotation(const DirectX::SimpleMath::Vector3& rot)
    {
        m_rotation = rot;
    }

    /*
     * @brief ローカル変換行列を取得
     *
     * @return ローカル変換行列
     */
    DirectX::SimpleMath::Matrix GetLocalMatrix() const
    {
        return (m_rotation.x == 0.0f && m_rotation.y == 0.0f && m_rotation.z == 0.0f)
                   ? DirectX::SimpleMath::Matrix::CreateTranslation(m_position)
                   : DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z) *
                         DirectX::SimpleMath::Matrix::CreateTranslation(m_position);
    }

    /*
     * @brief ワールド変換行列のアクセサ
     *
     * @return ワールド変換行列
     */
    DirectX::SimpleMath::Matrix GetWorldMatrix() const
    {
        const DirectX::SimpleMath::Matrix localMat = GetLocalMatrix();
        if (m_parent)
        {
            return localMat * m_parent->GetWorldMatrix();
        }
        return localMat;
    }

    /*
     * @brief ワールド座標を取得
     *
     * @return ワールド座標
     */
    DirectX::SimpleMath::Vector3 GetWorldPosition() const
    {
        if (!m_parent)
        {
            return m_position;
        }
        DirectX::SimpleMath::Matrix worldMat = GetWorldMatrix();
        return worldMat.Translation();
    }

    /*
     * @brief ワールド回転クォータニオンを取得
     *
     * @return ワールド回転クォータニオン
     */
    DirectX::SimpleMath::Quaternion GetWorldQuaternion() const
    {
        auto localQ = DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z);
        return m_parent ? (localQ * m_parent->GetWorldQuaternion()) : localQ;
    }

    DirectX::SimpleMath::Vector3 GetWorldRotation() const
    {
        if (!m_parent)
        {
            return m_rotation;
        }
        return ExtractEulerFromMatrix(GetWorldMatrix());
    }

    // 親オブジェクトを取得する
    GameObject* GetParent() const
    {
        return m_parent;
    }

    /*
     * @brief 子オブジェクトのリストを取得する
     *
     * @return 子オブジェクトの参照
     */
    const std::vector<std::shared_ptr<GameObject>>& GetChildren() const
    {
        return m_children;
    }

    /*
     * @brief 子オブジェクトを追加する
     *
     * @param child 追加する子オブジェクト
     * @param keepWorldTransform ワールド変換を維持したままローカル座標へ変換するかどうか
     */
    void AddChild(std::shared_ptr<GameObject> child, bool keepWorldTransform = false)
    {
        if (!child || child.get() == this || child->m_parent == this)
            return;

        // 自身の祖先を子にしようとしていないかチェック（循環参照防止）
        for (GameObject* p = this; p != nullptr; p = p->m_parent)
        {
            if (p == child.get())
                return;
        }

        DirectX::SimpleMath::Matrix prevWorld;
        if (keepWorldTransform)
        {
            prevWorld = child->GetWorldMatrix();
        }

        if (child->m_parent)
        {
            child->m_parent->RemoveChild(child.get());
        }

        child->m_parent = this;
        GameObject* added = child.get();
        m_children.push_back(std::move(child));

        if (keepWorldTransform)
        {
            // 親のワールド行列の逆行列を掛けて、新しいローカル変換を算出
            DirectX::SimpleMath::Matrix newLocal = prevWorld * GetWorldMatrix().Invert();
            added->SetPosition(newLocal.Translation());
            added->SetRotation(ExtractEulerFromMatrix(newLocal));
        }
    }

    /*
     * @brief 子オブジェクトを削除する
     *
     * @param child 削除する子オブジェクト
     */
    std::shared_ptr<GameObject> RemoveChild(GameObject* child)
    {
        if (!child)
            return nullptr;

        for (auto it = m_children.begin(); it != m_children.end(); ++it)
        {
            if (it->get() == child)
            {
                std::shared_ptr<GameObject> removed = std::move(*it);
                removed->m_parent = nullptr;
                m_children.erase(it);
                return removed;
            }
        }
        return nullptr;
    }

    /*
     * @brief 自身を現在の親から切り離す
     *
     * @param keepWorldTransform 切り離し後もワールド変換を維持するかどうか
     */
    std::shared_ptr<GameObject> DetachFromParent(bool keepWorldTransform = false)
    {
        if (!m_parent)
            return weak_from_this().lock();

        DirectX::SimpleMath::Matrix prevWorld;
        if (keepWorldTransform)
        {
            prevWorld = GetWorldMatrix();
        }

        std::shared_ptr<GameObject> self = m_parent->RemoveChild(this);

        if (self && keepWorldTransform)
        {
            SetPosition(prevWorld.Translation());
            SetRotation(ExtractEulerFromMatrix(prevWorld));
        }
        return self;
    }

    /*
     * @brief プレハブ名に関するアクセサ
     *
     * @return プレハブ名の参照
     */
    const std::string& GetPrefabName() const
    {
        return m_prefabName;
    }

    /*
     * @brief プレハブ名を設定する
     *
     * @param prefabName 設定するプレハブ名
     */
    void SetPrefabName(const std::string& prefabName)
    {
        m_prefabName = prefabName;
    }

    /*
     * @brief マップ設定などの保存処理から除外するかどうかを取得する
     *
     * @return 除外する場合は true
     */
    bool IsExcludedFromSave() const
    {
        return m_excludeFromSave;
    }

    /*
     * @brief マップ設定などの保存処理から除外するかどうかを設定する
     *
     * @param exclude 除外する場合は true
     */
    void SetExcludedFromSave(bool exclude)
    {
        m_excludeFromSave = exclude;
    }

    /*
     * @brief オブジェクトをJSONにシリアライズする
     *
     * @return シリアライズされたJSONデータ
     */
    nlohmann::json SerializeToJson() const
    {
        nlohmann::json j;
        j["name"] = m_name;
        if (!m_prefabName.empty())
        {
            j["prefabName"] = m_prefabName;
        }
        j["position"] = {m_position.x, m_position.y, m_position.z};
        j["rotation"] = {m_rotation.x, m_rotation.y, m_rotation.z};

        // コンポーネントの保存
        nlohmann::json comps = nlohmann::json::array();
        for (const auto& comp : GetAllComponents())
        {
            nlohmann::json cJson = comp->SaveToJson();
            if (!cJson.empty())
            {
                comps.push_back(std::move(cJson));
            }
        }
        j["components"] = std::move(comps);

        // 子オブジェクトの再帰的保存（保存除外フラグが立っている子はスキップ）
        nlohmann::json childrenArray = nlohmann::json::array();
        for (const auto& child : m_children)
        {
            if (child && !child->m_excludeFromSave)
            {
                childrenArray.push_back(child->SerializeToJson());
            }
        }
        j["children"] = std::move(childrenArray);

        return j;
    }

    /*
     * @brief JSONからオブジェクト階層をデシリアライズする
     *
     * @param context ゲームコンテキスト
     * @param j デシリアライズするJSONデータ
     * @return デシリアライズされたGameObjectのunique_ptr
     */
    static std::unique_ptr<GameObject> DeserializeFromJson(GameContext& context, const nlohmann::json& j);

protected:
    std::string m_name;                                           // オブジェクト名
    DirectX::SimpleMath::Vector3 m_position = {0.0f, 0.0f, 0.0f}; // ローカル位置
    DirectX::SimpleMath::Vector3 m_rotation = {0.0f, 0.0f, 0.0f}; // ローカル回転

    std::string m_prefabName;       // 元となったプレハブ名
    bool m_excludeFromSave = false; // 保存処理から除外するかどうか

    GameObject* m_parent = nullptr;                      // 親オブジェクトへのポインタ
    std::vector<std::shared_ptr<GameObject>> m_children; // 子オブジェクトのリスト

private:
    static DirectX::SimpleMath::Vector3 ExtractEulerFromMatrix(const DirectX::SimpleMath::Matrix& mat)
    {
        DirectX::SimpleMath::Matrix rotMat = mat;
        DirectX::SimpleMath::Vector3 scale;
        DirectX::SimpleMath::Quaternion rotQ;
        DirectX::SimpleMath::Vector3 trans;
        if (rotMat.Decompose(scale, rotQ, trans))
        {
            rotMat = DirectX::SimpleMath::Matrix::CreateFromQuaternion(rotQ);
        }
        else
        {
            rotMat = mat;
        }

        float sp = std::clamp(-rotMat._32, -1.0f, 1.0f);
        float pitch = std::asin(sp);
        float yaw = 0.0f;
        float roll = 0.0f;
        if (std::abs(std::cos(pitch)) > 1e-6f)
        {
            yaw = std::atan2(rotMat._31, rotMat._33);
            roll = std::atan2(rotMat._12, rotMat._22);
        }
        else
        {
            yaw = std::atan2(-rotMat._13, rotMat._11);
        }
        return {pitch, yaw, roll};
    }
};