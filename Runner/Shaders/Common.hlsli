#ifndef COMMON_HLSLI
#define COMMON_HLSLI

// 最大ローカルライト数
#define MAX_LIGHTS 8

// 座標変換用の定数バッファ
cbuffer TransformBuffer : register(b0)
{
    matrix g_World; // ワールド変換行列
    matrix g_View; // ビュー変換行列
    matrix g_Projection; // プロジェクション変換行列
};

// ローカルライトの構造体
struct LocalLight
{
    float3 Pos; // ライトのワールド位置
    float Range; // 光が届く最大範囲
    float3 Color; // ライトの色
    float Intensity; // 光の強度
    float3 Dir; // スポットライトの照射方向
    int Type; // ライトの種類
    float SpotInnerAngle; // スポットライトの内側コーン角
    float SpotOuterAngle; // スポットライトの外側コーン角度
    float2 Padding; // 16バイトアライメント調整用パディング
};

// ライティング全体のパラメータを管理する定数バッファ
cbuffer LightBuffer : register(b1)
{
    float3 g_CameraPos; // カメラのワールド位置
    float g_ParallaxScale; // 視差マップのスケール

    // グローバルライトの設定
    float3 g_GlobalLightDir; // グローバルライトの方向
    float g_GlobalLightIntensity; // グローバルライトの強さ
    float3 g_GlobalLightColor; // グローバルライトの色
    float g_AmbientIntensity; // 環境光の強さ

    // 複数ローカルライトの管理
    int g_LightCount; // アクティブなローカルライトの数
    float3 g_Padding; // パディング
    
    LocalLight g_LocalLights[MAX_LIGHTS]; // ローカルライトの配列
    
    float3 g_FogColor;
    float g_FogStart;
    float g_FogEnd;
    int g_FogEnabled;
    float2 g_FogPadding;
};

// 頂点シェーダーへの入力構造体
struct VS_INPUT
{
    float3 Pos : POSITION; // 頂点ローカル座標
    float2 Tex : TEXCOORD0; // UVテクスチャ座標
    float3 Normal : NORMAL; // 法線ベクトル
    float3 Tangent : TANGENT; // 接線ベクトル
};

// ピクセルシェーダーへの入力構造体
struct VS_OUTPUT
{
    float4 Pos : SV_POSITION; // 射影変換済みのクリップ空間座標
    float2 Tex : TEXCOORD0; // UVテクスチャ座標
    float3 wPos : POSITION; // 頂点座標
    float3 wNormal : NORMAL; // 法線ベクトル
    float3 wTangent : TANGENT; // 接線ベクトル
    float3 wBitangent : BITANGENT; // 従接線ベクトル
};

// 頂点シェーダーのメイン関数
VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output;
    
    // 頂点位置をローカル座標からワールド座標へ変換
    float4 wPos = mul(float4(input.Pos, 1.0f), g_World);
    output.wPos = wPos.xyz;
    
    // ワールド位置をビュー・プロジェクション行列で画面上の座標に変換
    output.Pos = mul(mul(wPos, g_View), g_Projection);
    
    // テクスチャ座標をピクセルシェーダーへ
    output.Tex = input.Tex;
    
    // 法線・接線・従接線をワールド空間に変換し、正規化
    output.wNormal = normalize(mul(input.Normal, (float3x3) g_World));
    output.wTangent = normalize(mul(input.Tangent, (float3x3) g_World));
    output.wBitangent = normalize(cross(output.wNormal, output.wTangent));
    
    return output;
}

// 共通サンプラーステート
SamplerState g_Sampler : register(s0);

#endif