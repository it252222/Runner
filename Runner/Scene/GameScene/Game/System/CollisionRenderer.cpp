#include "pch.h"
#include "CollisionRenderer.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include "../GameEngine/Engine/Component/BoxColliderComponent.h"
#include <GeometricPrimitive.h>

namespace
{
    // 定数
    constexpr float DEFAULT_SPHERE_RADIUS = 1.0f;
    constexpr size_t SPHERE_TESSELLATION = 16;
    constexpr float DEFAULT_BOX_SIZE = 1.0f;
    constexpr float EXTENTS_TO_SIZE_MULTIPLIER = 2.0f;
}

/**
 * @brief オブジェクトリストを受け取り、有効なコライダーのワイヤーフレームを描画する
 *
 * @param gameContext ゲーム全体のコンテキスト
 * @param view 現在のカメラのビュー行列
 * @param proj 現在のカメラのプロジェクション行列
 * @param objects 描画対象となるゲームオブジェクトのリスト
 */
void CollisionRenderer::Draw(GameContext& gameContext, const DirectX::XMMATRIX& view, const DirectX::XMMATRIX& proj, const std::vector<std::unique_ptr<GameObject>>& objects)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    // 描画用のプリミティブの生成。
    static std::unique_ptr<DirectX::GeometricPrimitive> spherePrimitive =
        DirectX::GeometricPrimitive::CreateSphere(context, DEFAULT_SPHERE_RADIUS, SPHERE_TESSELLATION);

    static std::unique_ptr<DirectX::GeometricPrimitive> boxPrimitive = DirectX::GeometricPrimitive::CreateBox(
        context, DirectX::XMFLOAT3(DEFAULT_BOX_SIZE, DEFAULT_BOX_SIZE, DEFAULT_BOX_SIZE));

    for (const auto& obj : objects)
    {
        DirectX::XMFLOAT3 objPos = obj->GetWorldPosition();

        // 球コライダーの描画
        if (auto* sphereCol = obj->GetComponent<SphereColliderComponent>())
        {
            if (sphereCol->enabled)
            {
                // ワールド空間における球のサイズと位置を取得
                auto sphere = sphereCol->GetWorldSphere(objPos);

                // 基準となるプリミティブを、実際のコライダーの半径で拡縮し、中心位置へ移動させる
                auto worldMat = DirectX::SimpleMath::Matrix::CreateScale(sphere.Radius) *
                                DirectX::SimpleMath::Matrix::CreateTranslation(sphere.Center);

                // ワイヤーフレームで緑色に描画
                spherePrimitive->Draw(worldMat, view, proj, DirectX::Colors::LimeGreen, nullptr, true);
            }
        }

        // ボックスコライダーの描画
        for (auto& comp : obj->GetAllComponents())
        {
            if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
            {
                if (boxCol->enabled)
                {
                    // ワールド空間におけるOBBを取得
                    auto obb = boxCol->GetWorldOBB(objPos, obj->GetRotation());

                    auto worldMat =
                        DirectX::SimpleMath::Matrix::CreateScale(obb.Extents.x * EXTENTS_TO_SIZE_MULTIPLIER,
                                                                 obb.Extents.y * EXTENTS_TO_SIZE_MULTIPLIER,
                                                                 obb.Extents.z * EXTENTS_TO_SIZE_MULTIPLIER) *
                        DirectX::SimpleMath::Matrix::CreateFromQuaternion(obb.Orientation) *
                        DirectX::SimpleMath::Matrix::CreateTranslation(obb.Center);         

                    boxPrimitive->Draw(worldMat, view, proj, DirectX::Colors::LimeGreen, nullptr, true);
                }
            }
        }
    }
}