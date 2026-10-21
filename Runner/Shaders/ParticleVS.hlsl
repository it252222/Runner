#include "Particle.hlsli"

// パーティクル用頂点シェーダー
GS_INPUT VS(VS_INPUT input)
{
    GS_INPUT output;
    
    // そのままジオメトリシェーダーへパススルーする
    output.Pos = input.Pos;
    output.Size = input.Size;
    output.Color = input.Color;
    
    return output;
}