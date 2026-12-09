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

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                DirectX::CXMMATRIX world);

private:
    // --- データ構造 ---

    // 壁を構成する1つの頂点情報
    struct Vertex
    {
        DirectX::XMFLOAT3 pos;     // 頂点のローカル座標
        DirectX::XMFLOAT2 tex;     // テクスチャのUV座標
        DirectX::XMFLOAT3 norm;    // 光の反射を計算するための法線ベクトル
        DirectX::XMFLOAT3 tangent; // ノーマルマップ計算用の接線ベクトル
    };

    // 頂点シェーダーに渡す座標変換用の定数バッファ
    struct TransformConstantBuffer
    {
        DirectX::XMFLOAT4X4 world;      // モデルをワールド空間に配置する行列
        DirectX::XMFLOAT4X4 view;       // カメラからの視点に変換する行列
        DirectX::XMFLOAT4X4 projection; // 3D空間を2D画面に投影する行列
    };

    // ピクセルシェーダーに渡すライティング・視差マッピング用の定数バッファ
    struct LightConstantBuffer
    {
        DirectX::XMFLOAT3 cameraPos; // カメラのワールド座標
        float parallaxScale;         // 視差マッピングによる凹凸の深さスケール

        DirectX::XMFLOAT3 globalLightDir;   // 環境光の差し込む方向
        float globalLightIntensity;         // 環境光の強さ
        DirectX::XMFLOAT3 globalLightColor; // 環境光の色
        float ambientIntensity;             // 影の底上げ光の強さ

        int activeLightCount;      // 有効な動的ライトの数
        DirectX::XMFLOAT3 padding; // パディング

        LocalLightData localLights[MAX_LIGHTS]; // 最大数までの動的ライト情報の配列

        DirectX::XMFLOAT3 fogColor;   // 霧の色
        float fogStart;               // 霧の開始距離
        float fogEnd;                 // 霧の終了距離
        int fogEnabled;               // 霧の有効フラグ
        DirectX::XMFLOAT2 fogPadding; // パディング
    };

private:
    // 描画用のDirectXリソース
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;       // 頂点データを保持するバッファ
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader; // 頂点の座標変換を行うシェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;   // 壁の色や陰影を計算するシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;   // 頂点データのメモリ配列形式を定義するレイアウト
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformCB;        // 座標変換行列用定数バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightCB;            // ライティング情報用定数バッファ

    // テクスチャリソース群
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_colorSRV;  // 色のテクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_normalSRV; // ノーマルマップ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_heightSRV; // 視差マッピング用マップ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_aoSRV;     // 影を表すAOマップ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_dripSRV;   // 壁を滴る水滴エフェクト用のマスクテクスチャ

    // 描画設定パラメータ
    float m_parallaxScale; // 視差マッピングの立体感を調整する値

    // ライト定数バッファの重複転送回避用キャッシュ
    LightConstantBuffer m_cachedLightCB = {};
    bool m_hasCachedLightCB = false;
};