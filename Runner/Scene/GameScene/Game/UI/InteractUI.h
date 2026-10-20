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
    void Render(GameContext& context, const DirectX::XMFLOAT3& position, DirectX::CXMMATRIX view,
                DirectX::CXMMATRIX proj);

private:
    // 頂点シェーダーに渡す座標変換マトリックス
    struct TransformBufferData
    {
        DirectX::XMMATRIX world;
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX projection;
    };

    // ピクセルシェーダーに渡す質感・ライティングパラメータ
    struct MaterialBuffer
    {
        float metallic;
        float smoothness;
        float lightIntensity;
        float padding; // 16バイトアライメント用のパディング
    };

    // 矢印の3Dモデルデータ
    std::shared_ptr<DirectX::Model> m_model;

    // アニメーション用の現在角度
    float m_angle = 0.0f;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture; // モデルに貼り付ける単色テクスチャ
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;  // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;    // ピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;    // 頂点データのメモリレイアウト
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer;     // 座標変換用の定数バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;         // 光源情報用の定数バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;      // マテリアル情報用の定数バッファ
};