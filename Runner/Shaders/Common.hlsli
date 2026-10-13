#ifndef COMMON_HLSLI
#define COMMON_HLSLI

// 座標用の定数バッファ
cbuffer TransformBuffer : register(b0)
{
    matrix g_World; // ワールド座標
    matrix g_View; // ビュー座標
    matrix g_Projection; // プロジェクション行列
};

// 照明用の定数バッファ
cbuffer LightBuffer : register(b1)
{
    // カメラ
    float3 g_CameraPos; // 12 bytes
    float g_ParallaxScale; // 4 bytes

    // グローバルライト（太陽光・月明かり）
    float3 g_GlobalLightDir; // 12 bytes (平行光源の方向)
    float g_GlobalLightIntensity; // 4 bytes (平行光源の強さ)
    float3 g_GlobalLightColor; // 12 bytes (平行光源の色)
    float g_AmbientIntensity; // 4 bytes (環境光・影の明るさ)

    // ローカルライト（LightComponent用）
    float3 g_LocalLightPos; // 12 bytes
    float g_LocalLightRange; // 4 bytes
    float3 g_LocalLightColor; // 12 bytes
    float g_LocalLightIntensity; // 4 bytes
    
    float3 g_LocalLightDir; // 12 bytes (スポットライトの向き)
    int g_LocalLightType; // 4 bytes (0 = Point, 1 = Spot)
    
    float g_SpotInnerAngle; // 4 bytes
    float g_SpotOuterAngle; // 4 bytes
    float2 padding2; // 8 bytes (16バイトアライメントのためのパディング)
};

// 頂点シェーダーへの入力構造体
struct VS_INPUT
{
    float3 Pos : POSITION; // 頂点座標
    float2 Tex : TEXCOORD0; // テクスチャUV座標
    float3 Normal : NORMAL; // 法線ベクトル
    float3 Tangent : TANGENT; // 接線ベクトル
};

// ピクセルシェーダーへの出力構造体
struct VS_OUTPUT
{
    float4 Pos : SV_POSITION; // システムの頂点座標
    float2 Tex : TEXCOORD0; // テクスチャUV座標
    float3 wPos : POSITION; // 頂点座標
    float3 wNormal : NORMAL; // 法線ベクトル
    float3 wTangent : TANGENT; // 接線ベクトル
    float3 wBitangent : BITANGENT; // 従接線ベクトル
};

// 頂点シェーダー
VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output;
    
    // 位置の計算
    float4 wPos = mul(float4(input.Pos, 1.0f), g_World);
    output.wPos = wPos.xyz;
    
    // 画面上の位置を決定させる
    output.Pos = mul(mul(wPos, g_View), g_Projection);
    
    // テクスチャ座標の受け渡し
    output.Tex = input.Tex;
    
    // ベクトルの計算
    output.wNormal = normalize(mul(input.Normal, (float3x3) g_World));
    output.wTangent = normalize(mul(input.Tangent, (float3x3) g_World));
    output.wBitangent = normalize(cross(output.wNormal, output.wTangent));
    
    // 出力
    return output;
}

SamplerState g_Sampler : register(s0);

#endif