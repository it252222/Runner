// Torch.h
#pragma once
#include "GameContext.h"
#include <DirectXMath.h>
#include <GeometricPrimitive.h>
#include <Effects.h>
#include <memory>

class Torch
{
public:
    Torch();
    void Initialize(GameContext& context);
    void Update(GameContext& context);
    void DrawDebug(DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    void SetPosition(const DirectX::XMFLOAT3& pos)
    {
        m_position = pos;
    }

    DirectX::XMFLOAT3 GetPosition() const;
    DirectX::XMFLOAT3 GetColor() const;
    float GetRange() const;

private:
    DirectX::XMFLOAT3 m_position;
    DirectX::XMFLOAT3 m_color;
    float m_range;
    std::unique_ptr<DirectX::GeometricPrimitive> m_shape;

    // 発光表現（陰影なし）にするためのカスタムエフェクトとレイアウト
    std::unique_ptr<DirectX::BasicEffect> m_effect;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
};