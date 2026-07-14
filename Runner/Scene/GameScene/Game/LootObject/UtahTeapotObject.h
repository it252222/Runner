#pragma once
#include "pch.h"
#include "GameContext.h"
#include <DirectXCollision.h>
#include <wrl/client.h>
#include <memory>

// 金塊オブジェクトの描画と当たり判定を管理するクラス
class UtahTeapotObject
{
public:
    void Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                    DirectX::SimpleMath::Vector3 rotation = DirectX::SimpleMath::Vector3::Zero);
    void Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);
    const DirectX::BoundingSphere& GetCollider() const
    {
        return m_collider;
    }

private:
    std::shared_ptr<DirectX::Model> m_model; // ★軽量化: shared_ptrに変更
    DirectX::SimpleMath::Vector3 m_position;
    DirectX::SimpleMath::Vector3 m_rotation;
    DirectX::BoundingSphere m_collider;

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