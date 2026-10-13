#pragma once
#include <string>
#include <vector>
#include <memory>
#include <DirectXMath.h>
#include <SimpleMath.h>
#include "../GameEngine/Engine/Component/ComponentOwner.h"

class ICollisionSource;

/**
 * @brief すべてのゲーム内オブジェクトの共通基底クラス（コンポーネント管理および親子階層構造に対応）
 */
class GameObject : public ComponentOwner, public std::enable_shared_from_this<GameObject>
{
public:
    /**
     * @brief コンストラクタ
     * @param name オブジェクトの名前
     */
    GameObject(const std::string& name) : m_name(name)
    {
    }

    virtual ~GameObject() = default;

    /**
     * @brief コンポーネントおよび配下の子オブジェクトの更新処理
     * @param dt デルタタイム（経過時間）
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

    /**
     * @brief コンポーネントおよび配下の子オブジェクトの描画処理
     * @param context ゲームコンテキスト
     * @param torchPos 松明のワールド座標
     * @param torchColor 松明の光の色
     * @param torchRange 松明の光の届く距離
     * @param cameraPos カメラのワールド座標
     * @param view ビュー行列
     * @param proj プロジェクション行列
     * @param showHitboxes ヒットボックスを表示するかどうか
     */
    virtual void Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                        float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                        DirectX::CXMMATRIX proj, bool showHitboxes = false)
    {
        // 自身のコンポーネントを描画
        for (auto& comp : GetAllComponents())
        {
            comp->Render(context, torchPos, torchColor, torchRange, cameraPos, view, proj, this, showHitboxes);
        }

        // 子オブジェクトの描画を再帰的に伝播
        for (auto& child : m_children)
        {
            child->Render(context, torchPos, torchColor, torchRange, cameraPos, view, proj, showHitboxes);
        }
    }

    // 名前のアクセサ
    const std::string& GetName() const
    {
        return m_name;
    }
    void SetName(const std::string& name)
    {
        m_name = name;
    }

    // 位置のアクセサ
    DirectX::SimpleMath::Vector3 GetPosition() const
    {
        return m_position;
    }
    virtual void SetPosition(const DirectX::SimpleMath::Vector3& pos)
    {
        m_position = pos;
    }

    // 回転のアクセサ
    DirectX::SimpleMath::Vector3 GetRotation() const
    {
        return m_rotation;
    }
    virtual void SetRotation(const DirectX::SimpleMath::Vector3& rot)
    {
        m_rotation = rot;
    }

    /**
     * @brief ワールド座標を取得する（親がいる場合は親の座標を加算）
     * @return ワールド空間での位置
     */
    DirectX::SimpleMath::Vector3 GetWorldPosition() const
    {
        if (m_parent)
        {
            return m_parent->GetWorldPosition() + m_position;
        }
        return m_position;
    }

    /**
     * @brief 親オブジェクトを取得する
     * @return 親オブジェクトのポインタ（ルートの場合はnullptr）
     */
    GameObject* GetParent() const
    {
        return m_parent;
    }

    /**
     * @brief 子オブジェクトのリストを取得する
     * @return 子オブジェクトのスマートポインタのベクター
     */
    const std::vector<std::shared_ptr<GameObject>>& GetChildren() const
    {
        return m_children;
    }

    /**
     * @brief 子オブジェクトを追加する
     * @param child 追加する子オブジェクト
     */
    void AddChild(std::shared_ptr<GameObject> child)
    {
        if (!child)
            return;
        child->m_parent = this;
        m_children.push_back(child);
    }

    /**
     * @brief 子オブジェクトを削除（切り離し）する
     * @param child 削除する子オブジェクトのポインタ
     */
    void RemoveChild(GameObject* child)
    {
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

    // プレハブ名に関するアクセサ
    const std::string& GetPrefabName() const
    {
        return m_prefabName;
    }
    void SetPrefabName(const std::string& prefabName)
    {
        m_prefabName = prefabName;
    }

protected:
    std::string m_name;                                           // オブジェクト名
    DirectX::SimpleMath::Vector3 m_position = {0.0f, 0.0f, 0.0f}; // ローカル位置
    DirectX::SimpleMath::Vector3 m_rotation = {0.0f, 0.0f, 0.0f}; // ローカル回転

    std::string m_prefabName; // 元となったプレハブ名

    // 親子関係用ポインタとリスト
    GameObject* m_parent = nullptr;                      // 親オブジェクトへのポインタ
    std::vector<std::shared_ptr<GameObject>> m_children; // 子オブジェクトのリスト
};