// 棚を描画するクラス
#pragma once
#include "pch.h"
#include "GameContext.h"
#include <DirectXCollision.h> // BoundingOrientedBox用
#include <wrl/client.h>       // ComPtr用

class Shelf
{
public:
    Shelf();
    void Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position, DirectX::SimpleMath::Vector3 rotation);
    void Update(GameContext& context);

    // 引数にカメラと松明の情報を追加
    void Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    // 当たり判定の取得
    const DirectX::BoundingOrientedBox& GetCollider() const
    {
        return m_collider;
    }

private:
    // モデル
    std::unique_ptr<DirectX::Model> m_model;

    // 位置と回転
    DirectX::SimpleMath::Vector3 m_position;
    DirectX::SimpleMath::Vector3 m_rotation;

    // 当たり判定用ボックス（回転対応）
    DirectX::BoundingOrientedBox m_collider;

    // 自作シェーダーとレイアウトを保持する変数
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;

    // シェーダーに送るための定数バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer; // b0レジスタ（座標用）
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;     // b1レジスタ（光用）
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;  // b2レジスタ（材質用）

    // b0用のデータ構造体
    struct TransformBufferData
    {
        DirectX::XMMATRIX world;
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX projection;
    };

    // b1用のデータ構造体
    struct LightBufferData
    {
        DirectX::XMFLOAT3 cameraPos;
        float parallaxScale;
        DirectX::XMFLOAT3 torchPos;
        float lightRange;
        DirectX::XMFLOAT3 lightColor;
        float time;
    };

    // b2用のデータ構造体
    struct MaterialBuffer
    {
        float metallic;            // 金属光沢の強さ
        float smoothness;          // 滑らかさ
        float lightIntensity;      // 光を受ける強さ
        float padding; // 余白
    };
};