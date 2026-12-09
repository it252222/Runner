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
void CollisionRenderer::Draw(GameContext& gameContext, const DirectX::XMMATRIX& view, const DirectX::XMMATRIX& proj,
                             const std::vector<std::unique_ptr<GameObject>>& objects)
{
    if (objects.empty())
        return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    if (!context)
        return;

    // 描画用のプリミティブの生成（デバイスコンテキスト変更時にも安全に再構築）
    static ID3D11DeviceContext* s_cachedContext = nullptr;
    static std::unique_ptr<DirectX::GeometricPrimitive> spherePrimitive;
    static std::unique_ptr<DirectX::GeometricPrimitive> boxPrimitive;

    if (s_cachedContext != context || !spherePrimitive || !boxPrimitive)
    {
        s_cachedContext = context;
        spherePrimitive =
            DirectX::GeometricPrimitive::CreateSphere(context, DEFAULT_SPHERE_RADIUS, SPHERE_TESSELLATION);
        boxPrimitive = DirectX::GeometricPrimitive::CreateBox(
            context, DirectX::XMFLOAT3(DEFAULT_BOX_SIZE, DEFAULT_BOX_SIZE, DEFAULT_BOX_SIZE));
    }

    for (const auto& obj : objects)
    {
        if (!obj)
            continue;

        const DirectX::XMFLOAT3 objPos = obj->GetWorldPosition();
        const DirectX::XMFLOAT3 objRot = obj->GetRotation();

        // 球コライダーの描画
        if (auto* sphereCol = obj->GetComponent<SphereColliderComponent>())
        {
            if (sphereCol->enabled)
            {
                // ワールド空間における球のサイズと位置を取得
                const auto sphere = sphereCol->GetWorldSphere(objPos);

                // 基準となるプリミティブを、実際のコライダーの半径で拡縮し、中心位置へ移動させる
                const DirectX::XMMATRIX worldMat =
                    DirectX::XMMatrixScaling(sphere.Radius, sphere.Radius, sphere.Radius) *
                    DirectX::XMMatrixTranslation(sphere.Center.x, sphere.Center.y, sphere.Center.z);

                // ワイヤーフレームで緑色に描画
                spherePrimitive->Draw(worldMat, view, proj, DirectX::Colors::LimeGreen, nullptr, true);
            }
        }

        // ボックスコライダーの描画
        for (const auto& comp : obj->GetAllComponents())
        {
            if (auto* boxCol = dynamic_cast<BoxColliderComponent*>(comp.get()))
            {
                if (boxCol->enabled)
                {
                    // ワールド空間におけるOBBを取得
                    const auto obb = boxCol->GetWorldOBB(objPos, objRot);
                    const DirectX::XMVECTOR orientation = DirectX::XMLoadFloat4(&obb.Orientation);

                    const DirectX::XMMATRIX worldMat =
                        DirectX::XMMatrixScaling(obb.Extents.x * EXTENTS_TO_SIZE_MULTIPLIER,
                                                 obb.Extents.y * EXTENTS_TO_SIZE_MULTIPLIER,
                                                 obb.Extents.z * EXTENTS_TO_SIZE_MULTIPLIER) *
                        DirectX::XMMatrixRotationQuaternion(orientation) *
                        DirectX::XMMatrixTranslation(obb.Center.x, obb.Center.y, obb.Center.z);

                    boxPrimitive->Draw(worldMat, view, proj, DirectX::Colors::LimeGreen, nullptr, true);
                }
            }
        }
    }
}