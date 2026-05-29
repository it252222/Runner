#pragma once
#include "GameContext.h"
#include "Scene/SceneA/SharedStructures.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <DirectXMath.h>

class Floor
{
private:
    struct Vertex
    {
        DirectX::XMFLOAT3 pos;
        DirectX::XMFLOAT2 tex;
        DirectX::XMFLOAT3 norm;
        DirectX::XMFLOAT3 tangent;
    };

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

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_puddleMaskSRV;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_reflectionTexture;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_reflectionRTV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_reflectionSRV;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_reflectionDSV;

    float m_parallaxScale;

public:
    Floor();
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);

    // world行列を受け取るRender関数
    void Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                DirectX::CXMMATRIX world);

    ID3D11RenderTargetView* GetReflectionRTV() const
    {
        return m_reflectionRTV.Get();
    }
    ID3D11DepthStencilView* GetReflectionDSV() const
    {
        return m_reflectionDSV.Get();
    }
};