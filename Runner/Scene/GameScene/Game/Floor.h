#pragma once
#include "GameContext.h"
#include "Scene/GameScene/SharedStructures.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <DirectXMath.h>
#include <SimpleMath.h> // ★追加：SimpleMathを使用するため

class Floor
{
private:
    // ==========================================
    // 構造体・定数定義
    // ==========================================
    struct Vertex
    {
        // ★ XMFLOAT から Vector へ変更！
        DirectX::SimpleMath::Vector3 pos;
        DirectX::SimpleMath::Vector2 tex;
        DirectX::SimpleMath::Vector3 norm;
        DirectX::SimpleMath::Vector3 tangent;
    };

public:
    Floor();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context, bool isCeiling = false);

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

private:
    // ==========================================
    // 内部変数（ステータス・コンポーネント）
    // ==========================================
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
    bool m_isCeiling;
};