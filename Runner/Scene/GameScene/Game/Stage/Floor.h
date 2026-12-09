#pragma once
#include "GameContext.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <DirectXMath.h>
#include <SimpleMath.h>

// 床および天井の描画を管理するクラス
class Floor
{
private:
    // 1つの頂点情報を表す構造体
    struct Vertex
    {
        DirectX::SimpleMath::Vector3 pos;     // 頂点座標
        DirectX::SimpleMath::Vector2 tex;     // UV座標
        DirectX::SimpleMath::Vector3 norm;    // 法線ベクトル
        DirectX::SimpleMath::Vector3 tangent; // 接線ベクトル
    };

    // 座標変換用の定数バッファ
    struct TransformConstantBuffer
    {
        DirectX::XMFLOAT4X4 world;      // ワールド変換行列
        DirectX::XMFLOAT4X4 view;       // ビュー変換行列
        DirectX::XMFLOAT4X4 projection; // プロジェクション変換行列
    };

    // 複数ライト・視差マッピング用の定数バッファ
    struct LightConstantBuffer
    {
        DirectX::XMFLOAT3 cameraPos; // カメラのワールド座標
        float parallaxScale;         // 視差マッピングの深さスケール

        DirectX::XMFLOAT3 globalLightDir;   // 平行光源の向き
        float globalLightIntensity;         // 平行光源の強さ
        DirectX::XMFLOAT3 globalLightColor; // 平行光源の色
        float ambientIntensity;             // アンビエント光の強さ

        int activeLightCount;      // 現在有効なポイント/スポットライトの数
        DirectX::XMFLOAT3 padding; // 16バイトアライメント用のパディング

        LocalLightData localLights[MAX_LIGHTS]; // 動的ライト情報の配列

        DirectX::XMFLOAT3 fogColor;   // 霧の色
        float fogStart;               // 霧の開始距離
        float fogEnd;                 // 霧の終了距離
        int fogEnabled;               // 霧の有効フラグ
        DirectX::XMFLOAT2 fogPadding; // パディング
    };

public:
    Floor();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context, bool isCeiling = false);
    void Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                DirectX::CXMMATRIX world);

private:
    // 描画用のDirectXリソース
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;       // 頂点バッファ
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader; // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;   // ピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;   // 頂点レイアウト
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformCB;        // 変換行列用定数バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightCB;            // ライト用定数バッファ

    // テクスチャリソース
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_colorSRV;  // カラーマップ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_normalSRV; // ノーマルマップ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_heightSRV; // スペキュラマップ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_aoSRV;     // オクルージョンマップ

    // 描画設定パラメータ
    float m_parallaxScale; // 視差マッピングの凹凸スケール
    bool m_isCeiling;      // 天井として描画するかどうかのフラグ

    // ライト定数バッファの重複転送回避用キャッシュ
    LightConstantBuffer m_cachedLightCB = {};
    bool m_hasCachedLightCB = false;
};