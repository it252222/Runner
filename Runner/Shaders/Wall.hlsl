#include "Common.hlsli"

Texture2D g_ColorMap : register(t0);
Texture2D g_NormalMap : register(t1);
Texture2D g_HeightMap : register(t2);
Texture2D g_AOMap : register(t3);

static const float3 AMBIENT_COLOR = float3(0.05f, 0.05f, 0.05f);    // 環境光の基本色
static const float LIGHT_INTENSITY = 2.0f;                          // 松明の光の強調係数

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    float3 N = normalize(input.wNormal);
    float3 L = normalize(g_TorchPos - input.wPos);
    float dist = length(g_TorchPos - input.wPos);
    
    // 範囲外なら描画しない処理
    float attenuation = smoothstep(g_LightRange, 0.0f, dist);
    float diffuse = saturate(dot(N, L));
    
    float4 color = g_ColorMap.Sample(g_Sampler, input.Tex);
    float ao = g_AOMap.Sample(g_Sampler, input.Tex).r;
    
    // 定数を使用して計算
    float3 ambient = AMBIENT_COLOR * color.rgb * ao;
    float3 light = color.rgb * g_LightColor * diffuse * attenuation * LIGHT_INTENSITY;
    
    return float4(ambient + light, 1.0f);
}