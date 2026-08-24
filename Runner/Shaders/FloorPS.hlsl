#include "Common.hlsli"

Texture2D g_ColorMap : register(t0);
Texture2D g_NormalMap : register(t1);
Texture2D g_HeightMap : register(t2); // SpecularMapとして代用
Texture2D g_AOMap : register(t3);

static const float3 AMBIENT_COLOR = float3(0.05f, 0.05f, 0.05f);
static const float LIGHT_INTENSITY = 2.0f;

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
    
    float3 Nmap = g_NormalMap.Sample(g_Sampler, finalTex).xyz * 2.0f - 1.0f;
    N = normalize(mul(Nmap, TBN));

    float3 V = normalize(g_CameraPos - input.wPos);
    float3 L = normalize(g_TorchPos - input.wPos);
    float dist = length(g_TorchPos - input.wPos);
    float attenuation = smoothstep(g_LightRange, 0.0f, dist);
    
    float diffuse = saturate(dot(N, L));

    // スペキュラの計算
    float3 H = normalize(L + V);
    float specularIntensity = pow(max(dot(N, H), 0.0f), SPECULAR_POWER);
    
    // タイルの目地（溝）は光らないようにする
    float specMask = g_HeightMap.Sample(g_Sampler, finalTex).r;
    float3 specular = g_LightColor * specularIntensity * attenuation * SPECULAR_STRENGTH * specMask;

    float3 ambient = AMBIENT_COLOR * baseColor.rgb * ao;
    float3 litFloor = baseColor.rgb * g_LightColor * diffuse * attenuation * LIGHT_INTENSITY;
    
    // 幻影（反射マップ）を削除し、スペキュラを合成
    float3 finalFloorColor = ambient + litFloor + specular;

    return float4(finalFloorColor, 1.0f);
}