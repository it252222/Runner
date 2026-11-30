#include "Common.hlsli"

Texture2D g_ColorMap : register(t0);
Texture2D g_NormalMap : register(t1);
Texture2D g_HeightMap : register(t2);
Texture2D g_AOMap : register(t3);
Texture2D g_DripMap : register(t4);
Texture2D g_ReflectionMap : register(t5);

static const float DRIP_SPEED = 0.5f; // 水滴の流れる速度
static const float SPECULAR_POWER = 32.0f; // スペキュラーの強さ
static const float WET_DARKENING = 0.6f; // 濡れたときの暗化係数
static const float WALL_REFLECTIVITY = 0.3f; // 壁の反射率

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // TBN行列の構築
    float3 T = normalize(input.wTangent);
    float3 N = normalize(input.wNormal);
    float3 B = normalize(cross(N, T));
    float3x3 TBN = float3x3(T, B, N);

    // ビュー方向の計算
    float3 V = normalize(g_CameraPos - input.wPos);
    float2 finalTex = input.Tex;

    // テクスチャのサンプリング
    float4 color = g_ColorMap.Sample(g_Sampler, finalTex);
    float ao = g_AOMap.Sample(g_Sampler, finalTex).r;
    
    // 法線マップのサンプリングとTBN変換
    float3 Nmap = g_NormalMap.Sample(g_Sampler, finalTex).xyz * 2.0f - 1.0f;
    N = normalize(mul(Nmap, TBN));

    // 水滴・濡れマスクによる色とスペキュラーの変化
    float2 dripUV = finalTex;
    float dripMask = g_DripMap.Sample(g_Sampler, dripUV).r;
    color.rgb *= lerp(1.0f, WET_DARKENING, dripMask);

    // 環境光
    float3 ambient = color.rgb * g_GlobalLightColor * g_AmbientIntensity * ao;

    // グローバルライト
    float3 L_global = normalize(-g_GlobalLightDir);
    float diffuse_global = max(dot(N, L_global), 0.0f);
    float3 globalLight = color.rgb * g_GlobalLightColor * diffuse_global * g_GlobalLightIntensity;
    
    // スペキュラーの計算
    float3 H_global = normalize(L_global + V);
    float specIntensity_global = pow(max(dot(N, H_global), 0.0f), SPECULAR_POWER);
    float3 specular_global = g_GlobalLightColor * specIntensity_global * dripMask * g_GlobalLightIntensity;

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
        
        // スポットライト判定
        float cosDir = dot(-L_local, normalize(g_LocalLights[i].Dir));
        float spotEffect = smoothstep(cos(g_LocalLights[i].SpotOuterAngle), cos(g_LocalLights[i].SpotInnerAngle), cosDir);
        float isSpot = float(g_LocalLights[i].Type == 1);
        attenuation *= lerp(1.0f, spotEffect, isSpot);
        
        // ディフューズとスペキュラーの計算
        float diffuse_local = max(dot(N, L_local), 0.0f);
        float3 localLight = color.rgb * g_LocalLights[i].Color * diffuse_local * attenuation * g_LocalLights[i].Intensity;
        
        // スペキュラーの計算
        float3 H_local = normalize(L_local + V);
        float specIntensity_local = pow(max(dot(N, H_local), 0.0f), SPECULAR_POWER);
        float3 specular_local = g_LocalLights[i].Color * specIntensity_local * dripMask * attenuation * g_LocalLights[i].Intensity;

        // 合計に加算
        totalLocalLight += localLight;
        totalSpecularLocal += specular_local;
    }

    float3 baseLitColor = ambient + globalLight + specular_global + totalLocalLight + totalSpecularLocal;

    // 反射処理
    uint screenWidth, screenHeight;
    g_ReflectionMap.GetDimensions(screenWidth, screenHeight);
    
    // スクリーンサイズが有効かどうかを判定
    float isValidScreen = step(1.0f, float(screenWidth)) * step(1.0f, float(screenHeight));
    
    // 反射座標の計算
    float2 reflectionUV = input.Pos.xy / float2(max(1.0f, (float) screenWidth), max(1.0f, (float) screenHeight));
    float2 distortion = N.xy * 0.02f;
    float4 reflectionColor = g_ReflectionMap.Sample(g_Sampler, reflectionUV + distortion);
    
    // 有効な場合のみ反射をブレンド
    float3 finalColor = lerp(baseLitColor, lerp(baseLitColor, reflectionColor.rgb, WALL_REFLECTIVITY), isValidScreen);

    // フォグ（霧）の適用
    if (g_FogEnabled != 0)
    {
        float camDist = length(g_CameraPos - input.wPos);
        float fogFactor = saturate((camDist - g_FogStart) / max(0.0001f, g_FogEnd - g_FogStart));
        finalColor = lerp(saturate(finalColor), g_FogColor, fogFactor);
    }

    // 色を返す
    return float4(saturate(finalColor), 1.0f);
}