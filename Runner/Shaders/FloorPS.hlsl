#include "Common.hlsli"

Texture2D g_ColorMap : register(t0);
Texture2D g_NormalMap : register(t1);
Texture2D g_HeightMap : register(t2);
Texture2D g_AOMap : register(t3);

static const float SPECULAR_POWER = 48.0f; // スペキュラーのハイライトの鋭さ
static const float SPECULAR_STRENGTH = 3.0f; // スペキュラーの反射強度

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // 法線マップの構築
    float3 T = normalize(input.wTangent);
    float3 N = normalize(input.wNormal);
    float3 B = normalize(cross(N, T));
    float3x3 TBN = float3x3(T, B, N);

    float2 finalTex = input.Tex;
    
    // 各種テクスチャからのサンプリング
    float4 baseColor = g_ColorMap.Sample(g_Sampler, finalTex);
    float ao = g_AOMap.Sample(g_Sampler, finalTex).r;
    float specMask = g_HeightMap.Sample(g_Sampler, finalTex).r;
    
    // 法線マップから法線を取り出し、ワールド空間に変換
    float3 Nmap = g_NormalMap.Sample(g_Sampler, finalTex).xyz * 2.0f - 1.0f;
    N = normalize(mul(Nmap, TBN));
    float3 V = normalize(g_CameraPos - input.wPos);

    // 環境光の計算
    float3 ambient = baseColor.rgb * g_GlobalLightColor * g_AmbientIntensity * ao;

    // グローバルライトの計算
    float3 L_global = normalize(-g_GlobalLightDir);
    float diffuse_global = max(dot(N, L_global), 0.0f);
    float3 globalLight = baseColor.rgb * g_GlobalLightColor * diffuse_global * g_GlobalLightIntensity;
    
    // グローバルライトのスペキュラー計算
    float3 H_global = normalize(L_global + V);
    float specIntensity_global = pow(max(dot(N, H_global), 0.0f), SPECULAR_POWER);
    float3 specular_global = g_GlobalLightColor * specIntensity_global * SPECULAR_STRENGTH * specMask * g_GlobalLightIntensity;

    // ローカルライトの計算
    float3 totalLocalLight = float3(0.0f, 0.0f, 0.0f);
    float3 totalSpecularLocal = float3(0.0f, 0.0f, 0.0f);

    // ローカルライトのループ
    for (int i = 0; i < g_LightCount; ++i)
    {
        // ローカルライトの方向と距離の計算
        float3 L_local = normalize(g_LocalLights[i].Pos - input.wPos);
        float dist = length(g_LocalLights[i].Pos - input.wPos);
        float attenuation = smoothstep(g_LocalLights[i].Range, 0.0f, dist);
        
        // スポットライト効果の計算
        float cosDir = dot(-L_local, normalize(g_LocalLights[i].Dir));
        float spotEffect = smoothstep(cos(g_LocalLights[i].SpotOuterAngle), cos(g_LocalLights[i].SpotInnerAngle), cosDir);
        
        // Typeが1のときは spotEffect を掛け、0のときは 1.0 を掛ける
        float isSpot = float(g_LocalLights[i].Type == 1);
        attenuation *= lerp(1.0f, spotEffect, isSpot);
        
        // 拡散反射光
        float diffuse_local = max(dot(N, L_local), 0.0f);
        float3 localLight = baseColor.rgb * g_LocalLights[i].Color * diffuse_local * attenuation * g_LocalLights[i].Intensity;
        
        // 鏡面反射光
        float3 H_local = normalize(L_local + V);
        float specIntensity_local = pow(max(dot(N, H_local), 0.0f), SPECULAR_POWER);
        float3 specular_local = g_LocalLights[i].Color * specIntensity_local * attenuation * SPECULAR_STRENGTH * specMask * g_LocalLights[i].Intensity;

        // 合計に加算
        totalLocalLight += localLight;
        totalSpecularLocal += specular_local;
    }

    // 全ての光を合算
    float3 finalFloorColor = ambient + globalLight + specular_global + totalLocalLight + totalSpecularLocal;

    // フォグの適用
    if (g_FogEnabled != 0)
    {
        float camDist = length(g_CameraPos - input.wPos);
        float fogFactor = saturate((camDist - g_FogStart) / max(0.0001f, g_FogEnd - g_FogStart));
        finalFloorColor = lerp(saturate(finalFloorColor), g_FogColor, fogFactor);
    }

    // 色を返す
    return float4(saturate(finalFloorColor), 1.0f);
}