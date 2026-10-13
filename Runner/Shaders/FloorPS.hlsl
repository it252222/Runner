#include "Common.hlsli"

Texture2D g_ColorMap : register(t0);
Texture2D g_NormalMap : register(t1);
Texture2D g_HeightMap : register(t2); // SpecularMapとして代用
Texture2D g_AOMap : register(t3);

static const float SPECULAR_POWER = 48.0f;
static const float SPECULAR_STRENGTH = 3.0f;

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    float3 T = normalize(input.wTangent);
    float3 N = normalize(input.wNormal);
    float3 B = normalize(cross(N, T));
    float3x3 TBN = float3x3(T, B, N);

    float2 finalTex = input.Tex;
    
    float4 baseColor = g_ColorMap.Sample(g_Sampler, finalTex);
    float ao = g_AOMap.Sample(g_Sampler, finalTex).r;
    float specMask = g_HeightMap.Sample(g_Sampler, finalTex).r;
    
    float3 Nmap = g_NormalMap.Sample(g_Sampler, finalTex).xyz * 2.0f - 1.0f;
    N = normalize(mul(Nmap, TBN));
    float3 V = normalize(g_CameraPos - input.wPos);

    // 1. 環境光
    float3 ambient = baseColor.rgb * g_GlobalLightColor * g_AmbientIntensity * ao;

    // 2. グローバルライト
    float3 L_global = normalize(-g_GlobalLightDir);
    float diffuse_global = max(dot(N, L_global), 0.0f);
    float3 globalLight = baseColor.rgb * g_GlobalLightColor * diffuse_global * g_GlobalLightIntensity;
    
    float3 H_global = normalize(L_global + V);
    float specIntensity_global = pow(max(dot(N, H_global), 0.0f), SPECULAR_POWER);
    float3 specular_global = g_GlobalLightColor * specIntensity_global * SPECULAR_STRENGTH * specMask * g_GlobalLightIntensity;

    // 3. ローカルライト
    float3 L_local = normalize(g_LocalLightPos - input.wPos);
    float dist = length(g_LocalLightPos - input.wPos);
    float attenuation = smoothstep(g_LocalLightRange, 0.0f, dist);
    
    if (g_LocalLightType == 1)
    {
        float cosDir = dot(-L_local, normalize(g_LocalLightDir));
        float spotEffect = smoothstep(cos(g_SpotOuterAngle), cos(g_SpotInnerAngle), cosDir);
        attenuation *= spotEffect;
    }
    
    float diffuse_local = max(dot(N, L_local), 0.0f);
    float3 localLight = baseColor.rgb * g_LocalLightColor * diffuse_local * attenuation * g_LocalLightIntensity;
    
    float3 H_local = normalize(L_local + V);
    float specIntensity_local = pow(max(dot(N, H_local), 0.0f), SPECULAR_POWER);
    float3 specular_local = g_LocalLightColor * specIntensity_local * attenuation * SPECULAR_STRENGTH * specMask * g_LocalLightIntensity;

    float3 finalFloorColor = ambient + globalLight + specular_global + localLight + specular_local;

    return float4(saturate(finalFloorColor), 1.0f);
}