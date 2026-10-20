#pragma once
#include <vector>
#include <memory>
#include <DirectXMath.h>
#include "GameContext.h"

class GameObject;

// コライダーのデバッグ描画を担うクラス
class CollisionRenderer
{
public:
    // コライダーのワイヤーフレームを描画する
    static void Draw(GameContext& gameContext, const DirectX::XMMATRIX& view, const DirectX::XMMATRIX& proj,
                     const std::vector<std::unique_ptr<GameObject>>& objects);
};