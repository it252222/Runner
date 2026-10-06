#pragma once
#include "pch.h"
#include "GameContext.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include <wrl/client.h>
#include <memory>
#include <GeometricPrimitive.h>

// GameObject を継承させる
class UtahTeapotObject : public GameObject
{
public:
    // コンストラクタで名前を設定
    UtahTeapotObject(const std::string& name = "UtahTeapot") : GameObject(name)
    {
    }

    void Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                    DirectX::SimpleMath::Vector3 rotation = DirectX::SimpleMath::Vector3::Zero);

    void Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                bool showHitboxes = false);

private:
    std::shared_ptr<DirectX::Model> m_model;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;

    std::unique_ptr<DirectX::GeometricPrimitive> m_debugSphere;

    // 位置データ
    struct TransformBufferData
    {
        DirectX::XMMATRIX world;
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX projection;
    };
    // ライトデータ
    struct LightBufferData
    {
        DirectX::XMFLOAT3 cameraPos;
        float parallaxScale;
        DirectX::XMFLOAT3 torchPos;
        float lightRange;
        DirectX::XMFLOAT3 lightColor;
        float time;
    };
    // マテリアルデータ
    struct MaterialBuffer
    {
        float metallic;
        float smoothness;
        float lightIntensity;
        float padding;
    };
};