// ParticlePS.hlsl
#include "Particle.hlsli"

Texture2D g_Texture : register(t0);
SamplerState g_Sampler : register(s0);

float4 PS(PS_INPUT input) : SV_TARGET
{
    float4 texColor = g_Texture.Sample(g_Sampler, input.Tex);
    
    // 黒の反転の強い方を使って光の形を抽出
    float shapeFromTex = max(texColor.a, 1.0f - texColor.r);

    // UV座標の中心(0.5, 0.5)からの距離を測る
    float dist = length(input.Tex - float2(0.5f, 0.5f));
    float glow = saturate(1.0f - (dist * 2.0f));
    
    // 画像の形と、プログラムで作った光を合体させる
    float intensity = max(shapeFromTex, glow);
    
    // 金色 × 光の強さ × 寿命のフェード
    float3 finalColor = input.Color.rgb * intensity * input.Color.a;
    
    return float4(finalColor, 1.0f);
}