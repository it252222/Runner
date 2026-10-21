#include "Particle.hlsli"

Texture2D g_Texture : register(t0);
SamplerState g_Sampler : register(s0);

float4 PS(PS_INPUT input) : SV_TARGET
{
    float4 texColor = g_Texture.Sample(g_Sampler, input.Tex);
    
    // テクスチャのアルファ値と反転した赤みを使って光の形状を抽出
    float shapeFromTex = max(texColor.a, 1.0f - texColor.r);

    // UV中心からの距離に応じたグローを計算
    float dist = length(input.Tex - float2(0.5f, 0.5f));
    float glow = saturate(1.0f - (dist * 2.0f));
    
    // テクスチャの形状とプログラムによるグローを合成
    float intensity = max(shapeFromTex, glow);
    
    // パーティクルのカラーと光の強さ、時間によるフェード
    float3 finalColor = input.Color.rgb * intensity * input.Color.a;
    
    return float4(finalColor, 1.0f);
}