#pragma once
#include "GameContext.h"
#include <DirectXMath.h>

class GameObject;

// シーン内の照明情報を管理・収集するクラス
class LightManager
{
public:
    // 毎フレームの描画前にGameContextのライト情報を初期化する
    static void ResetLightData(GameContext& context, const DirectX::XMFLOAT3& cameraPos);

    // オブジェクトとその子要素から有効なライトコンポーネントを収集する
    static void CollectLightsFromObject(GameObject* obj, GameContext& context);
};