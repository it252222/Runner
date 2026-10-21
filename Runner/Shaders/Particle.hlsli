// ジオメトリシェーダー用定数バッファ
cbuffer GSBuffer : register(b0)
{
    matrix View; // ビュー行列
    matrix Projection; // プロジェクション行列
    float3 CameraPos; // カメラ位置
    float padding; // パディング
};

// 頂点シェーダーへの入力構造体
struct VS_INPUT
{
    float3 Pos : POSITION; // パーティクル中心のワールド位置
    float Size : TEXCOORD1; // パーティクルのサイズ
    float4 Color : COLOR; // パーティクルのカラーとアルファ
};

// ジオメトリシェーダーへの入力
struct GS_INPUT
{
    float3 Pos : POSITION;
    float Size : TEXCOORD1;
    float4 Color : COLOR;
};

// ピクセルシェーダーへの入力
struct PS_INPUT
{
    float4 Pos : SV_POSITION; // 画面上のクリップ座標
    float2 Tex : TEXCOORD0; // ビルボード用UV座標
    float4 Color : COLOR; // カラー
};