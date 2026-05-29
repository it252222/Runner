#pragma once
#include "GameContext.h"
#include "Wall.h"
#include <vector>
#include <memory>
#include <DirectXMath.h>

class Stage
{
public:
    Stage();
    void Initialize(GameContext& context);

    // 登録されたすべての壁を描画する
    void Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

private:
    std::unique_ptr<Wall> m_wallResource;              // 壁の描画機能（1つだけ持てばOK）
    std::vector<DirectX::XMFLOAT4X4> m_wallTransforms; // 配置する複数の壁の座標データ
};