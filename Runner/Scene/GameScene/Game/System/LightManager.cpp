#include "pch.h"
#include "LightManager.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include "Scene/GameScene/Game/Component/LightComponent.h"

namespace
{
    constexpr DirectX::XMFLOAT3 DEFAULT_GLOBAL_DIR = {0.5f, -1.0f, 0.5f};
    constexpr float DEFAULT_GLOBAL_INTENSITY = 0.5f;
    constexpr DirectX::XMFLOAT3 DEFAULT_GLOBAL_COLOR = {0.8f, 0.9f, 1.0f};
    constexpr float DEFAULT_AMBIENT_INTENSITY = 0.2f;
}

/**
 * @brief 毎フレームの描画前にGameContextのライト情報を初期化する
 *
 * @param context ライト情報を格納するゲームコンテキスト
 * @param cameraPos 現在のカメラのワールド座標
 */
void LightManager::ResetLightData(GameContext& context, const DirectX::XMFLOAT3& cameraPos)
{
    // ライトデータを初期状態にリセット
    context.currentLightData = {};
    context.currentLightData.cameraPos = cameraPos;
    context.currentLightData.parallaxScale = 0.0f;

    // 環境光・平行光源をデフォルト値でセット
    context.currentLightData.globalLightDir = DEFAULT_GLOBAL_DIR;
    context.currentLightData.globalLightIntensity = DEFAULT_GLOBAL_INTENSITY;
    context.currentLightData.globalLightColor = DEFAULT_GLOBAL_COLOR;
    context.currentLightData.ambientIntensity = DEFAULT_AMBIENT_INTENSITY;

    // 動的ライトの登録数をリセット
    context.currentLightData.activeLightCount = 0;
}

/**
 * @brief 有効なライトコンポーネントを収集してコンテキストに登録する
 *
 * @param obj 走査対象のルートオブジェクト
 * @param context ライト情報を蓄積するゲームコンテキスト
 */
void LightManager::CollectLightsFromObject(GameObject* obj, GameContext& context)
{
    if (!obj)
        return;

    auto& lightData = context.currentLightData;

    // オブジェクトがLightComponentを持っているか確認
    if (auto* lightComp = obj->GetComponent<LightComponent>())
    {
        // ライトが有効、かつシェーダー側の上限数に達していない場合のみ登録
        if (lightComp->enabled && lightData.activeLightCount < MAX_LIGHTS)
        {
            const int idx = lightData.activeLightCount;
            auto& dstLight = lightData.localLights[idx];

            // ライトのワールド座標計算（オフセットがゼロの場合は行列変換をスキップ）
            const DirectX::SimpleMath::Vector3 worldPos = obj->GetWorldPosition();
            if (lightComp->offset.x == 0.0f && lightComp->offset.y == 0.0f && lightComp->offset.z == 0.0f)
            {
                dstLight.pos = worldPos;
            }
            else
            {
                const DirectX::SimpleMath::Matrix worldMat = obj->GetWorldMatrix();
                const DirectX::XMVECTOR localOffset = DirectX::XMLoadFloat3(&lightComp->offset);
                const DirectX::XMVECTOR worldOffset = DirectX::XMVector3TransformNormal(localOffset, worldMat);
                const DirectX::XMVECTOR finalPosVec =
                    DirectX::XMVectorAdd(DirectX::XMLoadFloat3(&worldPos), worldOffset);
                DirectX::XMStoreFloat3(&dstLight.pos, finalPosVec);
            }

            // ローカルライト情報の登録
            dstLight.range = lightComp->range;
            dstLight.color = lightComp->color;
            dstLight.intensity = lightComp->intensity;
            dstLight.dir = lightComp->direction;
            dstLight.type = static_cast<int>(lightComp->type);
            dstLight.innerAngle = lightComp->innerAngle;
            dstLight.outerAngle = lightComp->outerAngle;

            // グローバルライトの上書き判定
            if (lightComp->overrideGlobalLight)
            {
                lightData.globalLightDir = lightComp->globalDir;
                lightData.globalLightIntensity = lightComp->globalIntensity;
                lightData.globalLightColor = lightComp->globalColor;
                lightData.ambientIntensity = lightComp->ambientIntensity;
            }

            lightData.activeLightCount++;
        }
    }

    // 子オブジェクトに対しても再帰的にライト収集を実行
    for (const auto& child : obj->GetChildren())
    {
        CollectLightsFromObject(child.get(), context);
    }
}