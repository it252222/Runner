#pragma once
#include <nlohmann/json.hpp>

class GameObject;
class ICollisionSource;
struct GameContext;

// すべてのコンポーネントの基底クラス
class IComponent
{
public:
    virtual ~IComponent() = default;

    // Inspectorに表示する名前
    virtual const char* GetTypeName() const = 0;

    // 値が変更されたら true
    virtual bool DrawInspector() = 0;

// 毎フレームの更新処理
    virtual void Update(float /*dt*/, GameObject* /*owner*/, const ICollisionSource* /*collisionSource*/)
    {
    }

    // 描画処理
    virtual void Render(GameContext& /*context*/, const DirectX::XMFLOAT3& /*torchPos*/,
                        const DirectX::XMFLOAT3& /*torchColor*/, float /*torchRange*/,
                        const DirectX::XMFLOAT3& /*cameraPos*/, DirectX::CXMMATRIX /*view*/,
                        DirectX::CXMMATRIX /*proj*/, GameObject* /*owner*/, bool /*showHitboxes*/ = false)
    {
    }

    // json読み書き用
    virtual nlohmann::json SaveToJson() const
    {
        nlohmann::json j;
        j["type"] = GetTypeName();
        return j;
    }
    virtual void LoadFromJson(const nlohmann::json& /*j*/)
    {
    }

    // モデル読み込みなど、GameContextが必要な後処理用
    virtual void OnInstantiated(GameContext& /*context*/)
    {
    }
};