// ParticlePS.hlsl
#include "Particle.hlsli"

Texture2D g_Texture : register(t0);
SamplerState g_Sampler : register(s0);

float4 PS(PS_INPUT input) : SV_TARGET
{
    float4 texColor = g_Texture.Sample(g_Sampler, input.Tex);
    
    // ① 画像のアルファ(不透明度)か、黒の反転(1.0 - R)の強い方を使って「光の形」を抽出
    float shapeFromTex = max(texColor.a, 1.0f - texColor.r);

    // ② 万が一画像が真っ黒でも絶対に光るように、プログラムで「丸い光」を生成
    // UV座標の中心(0.5, 0.5)からの距離を測る
    float dist = length(input.Tex - float2(0.5f, 0.5f));
    float glow = saturate(1.0f - (dist * 2.0f)); // 中心が1、端が0のグラデーション
    
    // 画像の形と、プログラムで作った丸い光を合体させる
    float intensity = max(shapeFromTex, glow);
    
    // 金色(input.Color) × 光の強さ(intensity) × 寿命のフェード(input.Color.a)
    float3 finalColor = input.Color.rgb * intensity * input.Color.a;
    
    // アルファを1.0に固定して出力し、純粋な「光の足し算」を強制する！
    return float4(finalColor, 1.0f);
}