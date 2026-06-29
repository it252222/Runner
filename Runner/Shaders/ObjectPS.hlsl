#include "Common.hlsli"

// オブジェクトの材質パラメータを受け取る定数バッファ
cbuffer MaterialBuffer : register(b2)
{
    float g_Metallic; // 金属光沢の強さ（0.0で非金属、1.0で完全な金属）
    float g_Smoothness; // 表面の滑らかさ（0.0でザラザラ、1.0でツルツル）
    float g_LightIntensity;// 光を受ける強さ
    float2 padding; // 16バイトアライメント用
};

Texture2D g_ColorMap : register(t0); // 色画像
Texture2D g_NormalMap : register(t1); // ノーマルマップ（あれば）

static const float3 AMBIENT_COLOR = float3(0.05f, 0.05f, 0.05f);

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // テクスチャの色を取得
    float4 color = g_ColorMap.Sample(g_Sampler, input.Tex);
    
    float3 dx = ddx(input.wPos);
    float3 dy = ddy(input.wPos);
    float3 N = normalize(cross(dx, dy)); // 画面上のピクセルから面の向きを逆算
    
    // 光源へのベクトルと距離減衰
    float3 L = normalize(g_TorchPos - input.wPos);
    float dist = length(g_TorchPos - input.wPos);
    float attenuation = smoothstep(g_LightRange, 0.0f, dist);
    
    // 1. ディフューズ（拡散反射）
    // 金属度が高いほど、元の色は反射に使われるためディフューズは暗くなります
    float diffuse = abs(dot(N, L));
    float3 albedo = color.rgb * (1.0f - g_Metallic);
    float3 diffuseLight = albedo * g_LightColor * diffuse * attenuation * g_LightIntensity;
    
    // 2. スペキュラ（鏡面反射：金属光沢）
    float3 V = normalize(g_CameraPos - input.wPos);
    float3 H = normalize(L + V);
    // 滑らかさが高いほどハイライトが鋭く、金属度が高いほど色が強く乗る
    float specPower = lerp(1.0f, 128.0f, g_Smoothness);
    float specularIntensity = pow(max(dot(N, H), 0.0f), specPower);
    // 金属の場合はオブジェクト自身の色を反射に乗せる
    float3 specColor = lerp(float3(1, 1, 1), color.rgb, g_Metallic);
    float3 specularLight = specColor * g_LightColor * specularIntensity * attenuation * g_LightIntensity;
    
    // 環境光
    float3 ambient = AMBIENT_COLOR * color.rgb;
    
    // 最終出力
    return float4(ambient + diffuseLight + specularLight, color.a);
}