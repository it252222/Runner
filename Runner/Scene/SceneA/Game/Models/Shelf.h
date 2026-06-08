// 棚を描画するクラス
#pragma once
#include "pch.h"
#include "GameContext.h"

class Shelf
{
public:
    Shelf();
    void Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position, DirectX::SimpleMath::Vector3 rotation);
    void Update(GameContext& context);
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

private:
    // モデル
    std::unique_ptr<DirectX::Model> m_model;

};
