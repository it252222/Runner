#pragma once
#include "pch.h"
#include "GameContext.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include "../GameEngine/Engine/Component/BoxColliderComponent.h"
#include <wrl/client.h>
#include <memory>
#include <GeometricPrimitive.h>

// 迷路内に配置される棚の描画と当たり判定を管理するクラス
class Shelf : public GameObject
{
public:
    Shelf(const std::string& name = "Shelf") : GameObject(name)
    {
    }

    void Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                    DirectX::SimpleMath::Vector3 rotation = DirectX::SimpleMath::Vector3::Zero);

    void Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                bool showHitboxes = false);

private:
    // 座標変換用の定数バッファ
    struct TransformBufferData
    {
        DirectX::XMMATRIX world;      // ワールド変換行列
        DirectX::XMMATRIX view;       // ビュー変換行列
        DirectX::XMMATRIX projection; // プロジェクション変換行列
    };

    // マテリアルパラメータ用の定数バッファ
    struct MaterialBuffer
    {
        float metallic;       // 金属度
        float smoothness;     // 表面の滑らかさ
        float lightIntensity; // ライティングの強さ
        float padding;        // 16バイトアライメント用の余白
    };

private:
    // 3Dモデルリソース
    std::shared_ptr<DirectX::Model> m_model; // 棚の3Dモデル

    // 描画用のDirectX 11リソース
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader; // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;   // ピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;   // 頂点レイアウト
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer;    // 変換行列用定数バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;        // ライティング情報用定数バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;     // マテリアル用定数バッファ

    // デバッグ用表示リソース
    std::unique_ptr<DirectX::GeometricPrimitive> m_debugBox; // 当たり判定確認用のボックス形状プリミティブ
};