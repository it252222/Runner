#pragma once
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
    GameObject(const std::string& name) : m_name(name)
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

        // 子オブジェクトの更新を再帰的に伝播
        for (auto& child : m_children)
        {
            child->Update(dt, collisionSource);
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

        // 子オブジェクトの描画を再帰的に伝播
        for (auto& child : m_children)
        {
            child->Render(context, cameraPos, view, proj, showHitboxes);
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
     * @brief ワールド変換行列のアクセサ
     *
     * @return ワールド変換行列の参照
     */
    DirectX::SimpleMath::Matrix GetWorldMatrix() const
    {
        DirectX::SimpleMath::Matrix localMat =
            (m_rotation.x == 0.0f && m_rotation.y == 0.0f && m_rotation.z == 0.0f)
                ? DirectX::SimpleMath::Matrix::CreateTranslation(m_position)
                : DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z) *
                      DirectX::SimpleMath::Matrix::CreateTranslation(m_position);

        if (m_parent)
        {
            return localMat * m_parent->GetWorldMatrix();
        }
        return localMat;
    }

    /*
     * @brief ワールド座標を取得
     *
     * @return ワールド座標の参照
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
     */
    void AddChild(std::shared_ptr<GameObject> child)
    {
        if (!child || child.get() == this)
            return;

        if (child->m_parent)
        {
            child->m_parent->RemoveChild(child.get());
        }

        child->m_parent = this;
        m_children.push_back(std::move(child));
    }

    /*
     * @brief 子オブジェクトを削除する
     *
     * @param child 削除する子オブジェクト
     */
    void RemoveChild(GameObject* child)
    {
        if (!child)
            return;

        for (auto it = m_children.begin(); it != m_children.end(); ++it)
        {
            if (it->get() == child)
            {
                (*it)->m_parent = nullptr;
                m_children.erase(it);
                break;
            }
        }
    }

    /*
     * @brief 自身を現在の親から切り離す
     */
    void DetachFromParent()
    {
        if (m_parent)
        {
            m_parent->RemoveChild(this);
        }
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
     * @brief オブジェクトをJSONにシリアライズする
     *
     * @return シリアライズされたJSONデータ
     */
    nlohmann::json SerializeToJson() const
    {
        nlohmann::json j;
        j["name"] = m_name;
        j["position"] = {m_position.x, m_position.y, m_position.z};
        j["rotation"] = {m_rotation.y, m_rotation.x, m_rotation.z};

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

        // 子オブジェクトの再帰的保存
        nlohmann::json childrenArray = nlohmann::json::array();
        for (const auto& child : m_children)
        {
            childrenArray.push_back(child->SerializeToJson());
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

    std::string m_prefabName; // 元となったプレハブ名

    GameObject* m_parent = nullptr;                      // 親オブジェクトへのポインタ
    std::vector<std::shared_ptr<GameObject>> m_children; // 子オブジェクトのリスト
};