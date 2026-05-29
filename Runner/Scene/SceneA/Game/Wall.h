#pragma once
#include "GameContext.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <DirectXMath.h>
#include <DirectXCollision.h>

class Wall
{
public:
    Wall();
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                DirectX::CXMMATRIX world);

private:
    // シェーダーへ送るデータ構造体
    // 頂点データ
    struct Vertex
    {
        DirectX::XMFLOAT3 pos;
        DirectX::XMFLOAT2 tex;
        DirectX::XMFLOAT3 norm;
        DirectX::XMFLOAT3 tangent;
    };

    // 座標変換用の定数バッファ
    struct TransformConstantBuffer
    {
        DirectX::XMFLOAT4X4 world;
        DirectX::XMFLOAT4X4 view;
        DirectX::XMFLOAT4X4 projection;
    };

    // ライティング用の定数バッファ
    struct LightConstantBuffer
    {
        DirectX::XMFLOAT3 cameraPos;
        float parallaxScale;
        DirectX::XMFLOAT3 torchPos;
        float lightRange;
        DirectX::XMFLOAT3 lightColor;
        float time;
    };

private:
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformCB;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightCB;

    // 壁の画像達
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_colorSRV;  // 元画像
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_normalSRV; // ノーマルマップ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_heightSRV; // 深度マップ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_aoSRV;     // アンビエントオクルージョン
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_dripSRV;   // 下たる水の画像

    float m_parallaxScale;
};