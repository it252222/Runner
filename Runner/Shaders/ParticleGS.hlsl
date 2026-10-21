#include "Particle.hlsli"

// ポイントからカメラを向くビルボードを生成するジオメトリシェーダー
[maxvertexcount(4)]
void GS(point GS_INPUT input[1], inout TriangleStream<PS_INPUT> outputStream)
{
    float3 pos = input[0].Pos;
    float halfSize = input[0].Size * 0.5f;

    // カメラに向かわせるためのビルボード軸を計算
    float3 look = normalize(CameraPos - pos);
    float3 up = float3(0.0f, 1.0f, 0.0f);
    float3 right = normalize(cross(up, look));
    up = cross(look, right);

    // 四角形のUVと頂点オフセット
    float2 texcoords[4] = { float2(0, 1), float2(0, 0), float2(1, 1), float2(1, 0) };
    float2 offsets[4] = { float2(-1, -1), float2(-1, 1), float2(1, -1), float2(1, 1) };

    PS_INPUT output;
    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        // 四隅の頂点ワールド位置を計算し、ビュー・プロジェクション変換
        float3 vPos = pos + right * offsets[i].x * halfSize + up * offsets[i].y * halfSize;
        output.Pos = mul(float4(vPos, 1.0f), View);
        output.Pos = mul(output.Pos, Projection);
        output.Tex = texcoords[i];
        output.Color = input[0].Color;
        outputStream.Append(output);
    }
}