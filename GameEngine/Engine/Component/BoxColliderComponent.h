#pragma once
#include "../GameEngine/Engine/Component/IComponent.h"
#include <DirectXCollision.h>
#include <DirectXMath.h>
#include <nlohmann/json.hpp>
#include <cmath>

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

    // ドアなどのアニメーションに合わせて移動させるかどうかのフラグ
    bool moveWithDoor = false;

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
     * @brief ワールド変換行列から回転・スケールを反映したAABBとしての当たり判定を取得する
     *
     * @param worldMatrix 所有しているオブジェクトのワールド変換行列
     *
     * @return 計算されたワールド空間上のBoundingBox
     */
    DirectX::BoundingBox GetWorldBox(DirectX::CXMMATRIX worldMatrix) const
    {
        // 先にワールド空間のOBBを求め、全8頂点を包むAABBを生成する
        DirectX::BoundingOrientedBox obb = GetWorldOBB(worldMatrix);
        DirectX::XMFLOAT3 corners[DirectX::BoundingOrientedBox::CORNER_COUNT];
        obb.GetCorners(corners);

        DirectX::BoundingBox box;
        DirectX::BoundingBox::CreateFromPoints(box, DirectX::BoundingOrientedBox::CORNER_COUNT, corners,
                                               sizeof(DirectX::XMFLOAT3));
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

        // オイラーからクォータニオンを生成する
        DirectX::XMVECTOR quat = DirectX::XMQuaternionRotationRollPitchYaw(ownerRot.x, ownerRot.y, ownerRot.z);
        // OBBの向きとしてクォータニオンを保存
        DirectX::XMStoreFloat4(&obb.Orientation, quat);

        // ローカルオフセットをXMVECTORにロード
        DirectX::XMVECTOR localOffset = DirectX::XMLoadFloat3(&offset);
        // ベクトルを、オブジェクトの回転に合わせて回転させる
        DirectX::XMVECTOR rotOffset = DirectX::XMVector3Rotate(localOffset, quat);
        // オブジェクトのワールド座標に、回転後のオフセットを足して中心座標を求める
        DirectX::XMVECTOR worldCenter = DirectX::XMVectorAdd(DirectX::XMLoadFloat3(&ownerPos), rotOffset);

        // 計算した中心座標をストアする
        DirectX::XMStoreFloat3(&obb.Center, worldCenter);
        // サイズを設定する
        obb.Extents = extents;

        return obb;
    }

    /*
     * @brief ワールド変換行列から回転・スケールを反映したOBBとしての当たり判定を取得する
     *
     * @param worldMatrix 所有しているオブジェクトのワールド変換行列
     *
     * @return 計算されたワールド空間上のBoundingOrientedBox
     */
    DirectX::BoundingOrientedBox GetWorldOBB(DirectX::CXMMATRIX worldMatrix) const
    {
        DirectX::BoundingOrientedBox obb;

        // ワールド行列をスケール・回転クォータニオン・平行移動へ分解する
        DirectX::XMVECTOR scale;
        DirectX::XMVECTOR rotQuat;
        DirectX::XMVECTOR trans;
        if (!DirectX::XMMatrixDecompose(&scale, &rotQuat, &trans, worldMatrix))
        {
            // 分解に失敗した場合は等倍スケールとし、回転成分を行列から直接抽出する
            scale = DirectX::XMVectorSet(1.0f, 1.0f, 1.0f, 0.0f);
            rotQuat = DirectX::XMQuaternionRotationMatrix(worldMatrix);
        }

        // 回転クォータニオンを正規化する（ゼロに近い・非数等の場合は単位クォータニオンへ戻す）
        if (DirectX::XMVectorGetX(DirectX::XMQuaternionLengthSq(rotQuat)) > 1e-6f)
        {
            rotQuat = DirectX::XMQuaternionNormalize(rotQuat);
        }
        else
        {
            rotQuat = DirectX::XMQuaternionIdentity();
        }
        DirectX::XMStoreFloat4(&obb.Orientation, rotQuat);

        // ローカルオフセットをワールド行列で変換し、OBBの中心座標を求める
        const DirectX::XMVECTOR worldCenter =
            DirectX::XMVector3TransformCoord(DirectX::XMLoadFloat3(&offset), worldMatrix);
        DirectX::XMStoreFloat3(&obb.Center, worldCenter);

        // 各軸スケールの絶対値を掛けてOBBの半径（Extents）を算出する
        DirectX::XMFLOAT3 s;
        DirectX::XMStoreFloat3(&s, scale);
        obb.Extents =
            DirectX::XMFLOAT3(extents.x * std::abs(s.x), extents.y * std::abs(s.y), extents.z * std::abs(s.z));

        return obb;
    }

    // JSON形式にシリアライズする
    nlohmann::json SaveToJson() const override;

    // JSON形式からデシリアライズする
    void LoadFromJson(const nlohmann::json& /*j*/) override;
};