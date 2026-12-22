#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <DirectXCollision.h>
#include <DirectXMath.h>
#include <nlohmann/json.hpp>

// 球状の当たり判定を提供するコンポーネント
class SphereColliderComponent : public IComponent
{
public:
    // インスペクタに表示するコンポーネントの型名を取得する
    const char* GetTypeName() const override
    {
        return "Sphere Collider";
    }

    // 当たり判定が有効かどうか
    bool enabled = true;

    // オブジェクトの基準座標からのオフセット
    DirectX::XMFLOAT3 offset = {0.0f, 0.0f, 0.0f};

    // 当たり判定となる球の半径
    float radius = 1.0f;

    // インスペクタでのUI描画処理
    bool DrawInspector() override;

    // ワールド空間における境界球を計算して取得する
    DirectX::BoundingSphere GetWorldSphere(const DirectX::XMFLOAT3& ownerPos,
                                           const DirectX::XMFLOAT3& ownerRot = DirectX::XMFLOAT3(0, 0, 0)) const;

    // ワールド変換行列から境界球を計算して取得する
    DirectX::BoundingSphere GetWorldSphere(DirectX::CXMMATRIX worldMatrix) const;

    // JSON形式にシリアライズする
    nlohmann::json SaveToJson() const override;

    // JSON形式からデシリアライズする
    void LoadFromJson(const nlohmann::json& /*j*/) override;
};