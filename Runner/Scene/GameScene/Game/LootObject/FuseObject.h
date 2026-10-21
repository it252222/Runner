#pragma once
#include "pch.h"
#include "GameContext.h"
#include "../GameEngine/Engine/Component/GameObject.h"
#include "../GameEngine/Engine/Component/SphereColliderComponent.h"
#include <wrl/client.h>
#include <memory>
#include <GeometricPrimitive.h>

// マップ上に配置されるヒューズの描画と当たり判定を管理するクラス
class FuseObject : public GameObject
{
public:
    // コンストラクタ
    FuseObject(const std::string& name = "Fuse") : GameObject(name)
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
        DirectX::XMMATRIX world;      // ワールド変換行列
        DirectX::XMMATRIX view;       // ビュー変換行列
        DirectX::XMMATRIX projection; // プロジェクション変換行列
    };

    // マテリアルパラメータデータ
    struct MaterialBuffer
    {
        float metallic;       // 金属の質感の強さ
        float smoothness;     // 表面の滑らかさ
        float lightIntensity; // 照らされた際の光の反射強度
        float padding;        // パディング
    };

private:
    // 3Dモデル・リソース
    std::shared_ptr<DirectX::Model> m_model; // ヒューズの3Dモデル本体

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture; // オブジェクト用テクスチャ
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;  // カスタム頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;    // カスタムピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;    // 頂点データの入力レイアウト
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer;     // 座標変換行列バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;         // ライティング情報バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;      // マテリアル定数バッファ

    // --- デバッグ・検証用リソース ---
    std::unique_ptr<DirectX::GeometricPrimitive> m_debugSphere; // 当たり判定確認用のスフィアプリミティブ
};