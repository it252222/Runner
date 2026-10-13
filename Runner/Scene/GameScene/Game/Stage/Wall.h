#pragma once
#include "GameContext.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <DirectXMath.h>
#include <DirectXCollision.h>

// 壁の描画とパララックスマッピング・ライティングを管理するクラス
class Wall
{
public:
    Wall();

    // 初期化処理
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);

    // 描画処理
    void Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                DirectX::CXMMATRIX world);

private:
    struct Vertex
    {
        DirectX::XMFLOAT3 pos;
        DirectX::XMFLOAT2 tex;
        DirectX::XMFLOAT3 norm;
        DirectX::XMFLOAT3 tangent;
    };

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

        DirectX::XMFLOAT3 globalLightDir;
        float globalLightIntensity;
        DirectX::XMFLOAT3 globalLightColor;
        float ambientIntensity;

        DirectX::XMFLOAT3 localLightPos;
        float localLightRange;
        DirectX::XMFLOAT3 localLightColor;
        float localLightIntensity;

        DirectX::XMFLOAT3 localLightDir;
        int localLightType;

        float spotInnerAngle;
        float spotOuterAngle;
        DirectX::XMFLOAT2 padding2;
    };

private:
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformCB;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightCB;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_colorSRV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_normalSRV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_heightSRV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_aoSRV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_dripSRV;

    float m_parallaxScale;
};