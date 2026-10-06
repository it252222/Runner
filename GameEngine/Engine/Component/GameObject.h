#pragma once
#include <string>
#include <DirectXMath.h>
#include <SimpleMath.h>
#include "../GameEngine/Engine/Component/ComponentOwner.h"

class ICollisionSource;

// すべてのゲーム内オブジェクトの共通基底クラス
class GameObject : public ComponentOwner
{
public:
    GameObject(const std::string& name) : m_name(name)
    {}

    virtual ~GameObject() = default;

    // コンポーネントの更新
    virtual void Update(float dt, const ICollisionSource* collisionSource)
    {
        for (auto& comp : GetAllComponents())
        {
            comp->Update(dt, this, collisionSource);
        }
    }

    // コンポーネントの描画
    virtual void Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
        float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
        DirectX::CXMMATRIX proj, bool showHitboxes = false)
    {
        for (auto& comp : GetAllComponents())
        {
            comp->Render(context, torchPos, torchColor, torchRange, cameraPos, view, proj, this, showHitboxes);
        }
    }

    // オブジェクトの名前を取得
    const std::string& GetName() const
    {
        return m_name;
    }

    // 座標の取得と設定
    DirectX::SimpleMath::Vector3 GetPosition() const
    {
        return m_position;
    }
    virtual void SetPosition(const DirectX::SimpleMath::Vector3& pos)
    {
        m_position = pos;
    }

    // 回転の取得と設定
    DirectX::SimpleMath::Vector3 GetRotation() const
    {
        return m_rotation;
    }
    virtual void SetRotation(const DirectX::SimpleMath::Vector3& rot)
    {
        m_rotation = rot;
    }

    // 名前のセッター
    void SetName(const std::string& name) { m_name = name; }

    const std::string& GetPrefabName() const
    {
        return m_prefabName;
    }
    void SetPrefabName(const std::string& prefabName)
    {
        m_prefabName = prefabName;
    }

protected:
    std::string m_name;
    DirectX::SimpleMath::Vector3 m_position = { 0.0f, 0.0f, 0.0f };
    DirectX::SimpleMath::Vector3 m_rotation = { 0.0f, 0.0f, 0.0f };

    std::string m_prefabName;
};