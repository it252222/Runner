#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <DirectXCollision.h>
#include <DirectXMath.h>
#include <nlohmann/json.hpp>

// ボックスの当たり判定を提供するコンポーネントクラス
class BoxColliderComponent : public IComponent
{
public:
    // インスペクタに表示するコンポーネントの型名を取得する
    const char* GetTypeName() const override
    {
        return "Box Collider";
    }

    // 当たり判定が有効かどうか
    bool enabled = true;

    // ドアなどのアニメーションに合わせて移動させるかどうかの特別なフラグ
    bool moveWithDoor = true;

    // オブジェクトの基準座標からのローカルオフセット
    DirectX::XMFLOAT3 offset = {0.0f, 0.0f, 0.0f};

    // 箱の中心から各辺までの半分の長さ
    DirectX::XMFLOAT3 extents = {1.0f, 1.0f, 1.0f};

    // インスペクタでのUI描画処理
    bool DrawInspector() override;

    /*
     * @brief 回転を考慮しないAABBとしての当たり判定を取得する
     *
     * @param ownerPos 所有しているオブジェクトのワールド座標
     *
     * @return 計算されたワールド空間上のBoundingBox
     */
    DirectX::BoundingBox GetWorldBox(const DirectX::XMFLOAT3& ownerPos) const
    {
        DirectX::BoundingBox box;
        // オブジェクトの座標にオフセットを足してAABBの中心とする
        box.Center = DirectX::XMFLOAT3(ownerPos.x + offset.x, ownerPos.y + offset.y, ownerPos.z + offset.z);
        // 箱のサイズ（半径）を設定する
        box.Extents = extents;
        return box;
    }

    /*
     * @brief 回転を考慮したOBBとしての当たり判定を取得する
     *
     * @param ownerPos 所有しているオブジェクトのワールド座標
     * @param ownerRot 所有しているオブジェクトのワールド回転
     *
     * @return 計算されたワールド空間上のBoundingOrientedBox
     */
    DirectX::BoundingOrientedBox GetWorldOBB(const DirectX::XMFLOAT3& ownerPos, const DirectX::XMFLOAT3& ownerRot) const
    {
        DirectX::BoundingOrientedBox obb;

        // オブジェクトのオイラー角からクォータニオンを生成する
        DirectX::XMVECTOR quat = DirectX::XMQuaternionRotationRollPitchYaw(ownerRot.x, ownerRot.y, ownerRot.z);
        // OBBの向きとしてクォータニオンを保存
        DirectX::XMStoreFloat4(&obb.Orientation, quat);

        // ローカルオフセットをXMVECTORにロード
        DirectX::XMVECTOR localOffset = DirectX::XMLoadFloat3(&offset);
        // オフセットベクトルを、オブジェクトの回転に合わせて回転させる
        DirectX::XMVECTOR rotOffset = DirectX::XMVector3Rotate(localOffset, quat);
        // オブジェクトのワールド座標に、回転後のオフセットを足して中心座標を求める
        DirectX::XMVECTOR worldCenter = DirectX::XMVectorAdd(DirectX::XMLoadFloat3(&ownerPos), rotOffset);

        // 計算した中心座標をストアする
        DirectX::XMStoreFloat3(&obb.Center, worldCenter);
        // サイズを設定する
        obb.Extents = extents;

        return obb;
    }

    // JSON形式にシリアライズする
    nlohmann::json SaveToJson() const override;

    // JSON形式からデシリアライズする
    void LoadFromJson(const nlohmann::json& /*j*/) override;
};