#include "Particle.hlsli"

GS_INPUT VS(VS_INPUT input)
{
    GS_INPUT output;
    
    // CPUから受け取った「点」のデータを、そのままジオメトリシェーダーへ流す
    output.Pos = input.Pos;
    output.Size = input.Size;
    output.Color = input.Color;
    
    return output;
}