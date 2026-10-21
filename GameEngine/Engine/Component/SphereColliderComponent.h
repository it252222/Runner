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

    /*
     * @brief ワールド空間における境界球を計算して取得する
     *
     * @param ownerPos 所有しているオブジェクトのワールド座標
     * @param ownerRot 所有しているオブジェクトのワールド回転
     *
     * @return 計算されたワールド空間上のBoundingSphere
     */
    DirectX::BoundingSphere GetWorldSphere(const DirectX::XMFLOAT3& ownerPos,
                                           const DirectX::XMFLOAT3& ownerRot = DirectX::XMFLOAT3(0, 0, 0)) const
    {
        // 戻り値となる境界球の構造体
        DirectX::BoundingSphere sphere;

        // オブジェクトの回転から回転行列を生成
        DirectX::XMMATRIX rotMat = DirectX::XMMatrixRotationRollPitchYaw(ownerRot.x, ownerRot.y, ownerRot.z);
        // ローカルのオフセット座標をXMVECTORにロード
        DirectX::XMVECTOR offsetVec = DirectX::XMLoadFloat3(&offset);
        // ローカルオフセットを回転行列で変換
        DirectX::XMVECTOR rotatedOffset = DirectX::XMVector3TransformNormal(offsetVec, rotMat);

        // 計算結果のXMVECTORからXMFLOAT3にストアして戻す
        DirectX::XMFLOAT3 finalOffset;
        DirectX::XMStoreFloat3(&finalOffset, rotatedOffset);

        // オブジェクトのワールド座標に、回転後のオフセットを足して球の中心座標とする
        sphere.Center =
            DirectX::XMFLOAT3(ownerPos.x + finalOffset.x, ownerPos.y + finalOffset.y, ownerPos.z + finalOffset.z);
        // 球の半径を設定
        sphere.Radius = radius;

        // 構築した境界球を返す
        return sphere;
    }

    // JSON形式にシリアライズする
    nlohmann::json SaveToJson() const override;

    // JSON形式からデシリアライズする
    void LoadFromJson(const nlohmann::json& /*j*/) override;
};