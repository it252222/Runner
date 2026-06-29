// Scene/SceneA/SharedStructures.h
#pragma once
#include <DirectXMath.h>

struct TransformConstantBuffer
{
    DirectX::XMFLOAT4X4 world;
    DirectX::XMFLOAT4X4 view;
    DirectX::XMFLOAT4X4 projection;
};

struct LightConstantBuffer
{
    DirectX::XMFLOAT3 cameraPos;
    float parallaxScale;
    DirectX::XMFLOAT3 torchPos;
    float lightRange;
    DirectX::XMFLOAT3 lightColor;
    float time;
};