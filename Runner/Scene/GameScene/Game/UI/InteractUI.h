#pragma once
#include "pch.h"
#include "GameContext.h"
#include <wrl/client.h>
#include <memory>
#include <DirectXMath.h>

// オブジェクトにインタラクトできることを示すUI（矢印等）を描画するクラス
class InteractUI
{
public:
    void Initialize(GameContext& context);
    void Render(GameContext& context, const DirectX::XMFLOAT3& position, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj);

private:
    std::shared_ptr<DirectX::Model> m_model; // ★軽量化: shared_ptrに変更
    float m_angle = 0.0f;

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