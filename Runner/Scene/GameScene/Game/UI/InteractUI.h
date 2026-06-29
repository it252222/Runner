#pragma once
#include "pch.h"
#include "GameContext.h"
#include <wrl/client.h>
#include <memory>
#include <DirectXMath.h>

class InteractUI
{
public:
    void Initialize(GameContext& context);

    // アイテムの座標(position)を受け取り、その上に矢印を描画する
    void Render(GameContext& context, const DirectX::XMFLOAT3& position, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj);

private:
    std::unique_ptr<DirectX::Model> m_model;
    float m_angle = 0.0f;

    // ★追加：矢印を赤く塗るためのテクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture;

    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;

    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;

    struct TransformBufferData
    {
        DirectX::XMMATRIX world;
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX projection;
    };

    struct LightBufferData
    {
        DirectX::XMFLOAT3 cameraPos;
        float parallaxScale;
        DirectX::XMFLOAT3 torchPos;
        float lightRange;
        DirectX::XMFLOAT3 lightColor;
        float time;
    };

    struct MaterialBuffer
    {
        float metallic;
        float smoothness;
        float lightIntensity;
        float padding;
    };
};