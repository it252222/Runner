#pragma once
#include "pch.h"
#include "GameContext.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include <wrl/client.h>
#include <memory>
#include <GeometricPrimitive.h>

// マップ上に配置されるティーポットの描画と当たり判定を管理するクラス
class UtahTeapotObject : public GameObject
{
public:
    // コンストラクタ
    UtahTeapotObject(const std::string& name = "UtahTeapot") : GameObject(name)
    {
    }

    // オブジェクトの初期化
    void Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                    DirectX::SimpleMath::Vector3 rotation = DirectX::SimpleMath::Vector3::Zero);

    // オブジェクトの描画
    void Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                bool showHitboxes = false);

private:
    // 座標変換行列データ
    struct TransformBufferData
    {
        DirectX::XMMATRIX world;
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX projection;
    };

    // 材質データ
    struct MaterialBuffer
    {
        float metallic;
        float smoothness;
        float lightIntensity;
        float padding;
    };

private:
    std::shared_ptr<DirectX::Model> m_model; // ティーポットの3Dモデル

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture; // テクスチャ
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;  // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;    // ピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;    // 入力レイアウト
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer;     // 変換行列用定数バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;         // ライティング用定数バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;      // マテリアル用定数バッファ

    // デバッグリソース 
    std::unique_ptr<DirectX::GeometricPrimitive> m_debugSphere; // ヒットボックス表示用スフィア
};