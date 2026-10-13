#include "Common.hlsli"

// オブジェクトの材質パラメータを受け取る定数バッファ
cbuffer MaterialBuffer : register(b2)
{
    float g_Metallic; // 金属光沢の強さ（0.0で非金属、1.0で完全な金属）
    float g_Smoothness; // 表面の滑らかさ（0.0でザラザラ、1.0でツルツル）
    float g_LightIntensity; // 光を受ける強さ
    float2 padding; // 16バイトアライメント用
};

Texture2D g_ColorMap : register(t0); // 色画像
Texture2D g_NormalMap : register(t1); // ノーマルマップ（あれば）

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // テクスチャの色を取得
    float4 color = g_ColorMap.Sample(g_Sampler, input.Tex);
    
    float3 dx = ddx(input.wPos);
    float3 dy = ddy(input.wPos);
    float3 N = normalize(cross(dx, dy)); // 画面上のピクセルから面の向きを逆算
    float3 V = normalize(g_CameraPos - input.wPos);
    
    // 1. 環境光 (Ambient)
    float3 ambient = color.rgb * 0.1f;
    
    // 2. グローバルライト (Directional Light) の計算
    float3 L_global = normalize(-g_GlobalLightDir);
    float diffuse_global = max(dot(N, L_global), 0.0f);
    float3 globalLight = color.rgb * g_GlobalLightColor * diffuse_global * g_GlobalLightIntensity;
    
    float3 H_global = normalize(L_global + V);
    float specPower = lerp(1.0f, 128.0f, g_Smoothness);
    float specularIntensity_global = pow(max(dot(N, H_global), 0.0f), specPower);
    float3 specColor = lerp(float3(1, 1, 1), color.rgb, g_Metallic);
    float3 specularLight_global = specColor * g_GlobalLightColor * specularIntensity_global * g_GlobalLightIntensity;

    // 3. ローカルライト (LightComponent) の計算
    float3 L_local = normalize(g_LocalLightPos - input.wPos);
    float dist = length(g_LocalLightPos - input.wPos);
    float attenuation = smoothstep(g_LocalLightRange, 0.0f, dist);
    
    if (g_LocalLightType == 1) // スポットライト
    {
        float cosDir = dot(-L_local, normalize(g_LocalLightDir));
        float cosInner = cos(g_SpotInnerAngle);
        float cosOuter = cos(g_SpotOuterAngle);
        float spotEffect = smoothstep(cosOuter, cosInner, cosDir);
        attenuation *= spotEffect;
    }
    
    float diffuse_local = max(dot(N, L_local), 0.0f);
    float3 albedo = color.rgb * (1.0f - g_Metallic);
    float3 diffuseLight_local = albedo * g_LocalLightColor * diffuse_local * attenuation * g_LocalLightIntensity * g_LightIntensity;
    
    float3 H_local = normalize(L_local + V);
    float specularIntensity_local = pow(max(dot(N, H_local), 0.0f), specPower);
    float3 specularLight_local = specColor * g_LocalLightColor * specularIntensity_local * attenuation * g_LocalLightIntensity * g_LightIntensity;
    
    // 最終出力
    float3 finalColor = ambient + globalLight + specularLight_global + diffuseLight_local + specularLight_local;
    return float4(saturate(finalColor), color.a);
}