#ifndef COMMON_HLSLI
#define COMMON_HLSLI

#define MAX_LIGHTS 8

// 座標用の定数バッファ
cbuffer TransformBuffer : register(b0)
{
    matrix g_World; // ワールド座標
    matrix g_View; // ビュー座標
    matrix g_Projection; // プロジェクション行列
};

// ローカルライト構造体
struct LocalLight
{
    float3 Pos;
    float Range;
    float3 Color;
    float Intensity;
    float3 Dir;
    int Type;
    float SpotInnerAngle;
    float SpotOuterAngle;
    float2 Padding;
};

// 照明用の定数バッファ
cbuffer LightBuffer : register(b1)
{
    float3 g_CameraPos;
    float g_ParallaxScale;

    // グローバルライト
    float3 g_GlobalLightDir;
    float g_GlobalLightIntensity;
    float3 g_GlobalLightColor;
    float g_AmbientIntensity;

    // 複数ローカルライト用
    int g_LightCount;
    float3 g_Padding;
    
    LocalLight g_LocalLights[MAX_LIGHTS];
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