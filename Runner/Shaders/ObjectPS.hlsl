#include "Common.hlsli"

// オブジェクトの材質パラメータ
cbuffer MaterialBuffer : register(b2)
{
    float g_Metallic; // 金属度
    float g_Smoothness; // 滑らかさ
    float g_LightIntensity; // ライトの受光感度
    float2 padding; // パディング
};

Texture2D g_ColorMap : register(t0);
Texture2D g_NormalMap : register(t1);

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    float4 color = g_ColorMap.Sample(g_Sampler, input.Tex);
    
    // 画面微分値を用いた法線の自動計算
    float3 dx = ddx(input.wPos);
    float3 dy = ddy(input.wPos);
    float3 N = normalize(cross(dx, dy));
    float3 V = normalize(g_CameraPos - input.wPos);
   
    // 環境光
    float3 ambient = color.rgb * 0.1f;
    
    // グローバルライト
    float3 L_global = normalize(-g_GlobalLightDir);
    float diffuse_global = max(dot(N, L_global), 0.0f);
    float3 globalLight = color.rgb * g_GlobalLightColor * diffuse_global * g_GlobalLightIntensity;
    
    float3 H_global = normalize(L_global + V);
    float specPower = lerp(1.0f, 128.0f, g_Smoothness);
    float specularIntensity_global = pow(max(dot(N, H_global), 0.0f), specPower);
    float3 specColor = lerp(float3(1, 1, 1), color.rgb, g_Metallic);
    float3 specularLight_global = specColor * g_GlobalLightColor * specularIntensity_global * g_GlobalLightIntensity;

    // ローカルライトの計算
    float3 totalDiffuseLocal = float3(0.0f, 0.0f, 0.0f);
    float3 totalSpecularLocal = float3(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < g_LightCount; ++i)
    {
        float3 L_local = normalize(g_LocalLights[i].Pos - input.wPos);
        float dist = length(g_LocalLights[i].Pos - input.wPos);
        float attenuation = smoothstep(g_LocalLights[i].Range, 0.0f, dist);
        
        // スポットライト効果
        float cosDir = dot(-L_local, normalize(g_LocalLights[i].Dir));
        float spotEffect = smoothstep(cos(g_LocalLights[i].SpotOuterAngle), cos(g_LocalLights[i].SpotInnerAngle), cosDir);
        float isSpot = float(g_LocalLights[i].Type == 1);
        attenuation *= lerp(1.0f, spotEffect, isSpot);
        
        // 拡散反射光
        float diffuse_local = max(dot(N, L_local), 0.0f);
        float3 albedo = color.rgb * (1.0f - g_Metallic);
        float3 diffuseLight_local = albedo * g_LocalLights[i].Color * diffuse_local * attenuation * g_LocalLights[i].Intensity * g_LightIntensity;
        
        // 鏡面反射光
        float3 H_local = normalize(L_local + V);
        float specularIntensity_local = pow(max(dot(N, H_local), 0.0f), specPower);
        float3 specularLight_local = specColor * g_LocalLights[i].Color * specularIntensity_local * attenuation * g_LocalLights[i].Intensity * g_LightIntensity;
        
        totalDiffuseLocal += diffuseLight_local;
        totalSpecularLocal += specularLight_local;
    }
    
    float3 finalColor = ambient + globalLight + specularLight_global + totalDiffuseLocal + totalSpecularLocal;

    // フォグの適用
    if (g_FogEnabled != 0)
    {
        float camDist = length(g_CameraPos - input.wPos);
        float fogFactor = saturate((camDist - g_FogStart) / max(0.0001f, g_FogEnd - g_FogStart));
        finalColor = lerp(saturate(finalColor), g_FogColor, fogFactor);
    }

    return float4(saturate(finalColor), color.a);
}