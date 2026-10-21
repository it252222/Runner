struct VSInput
{
    float3 pos : POSITION; // 頂点位置
    float2 tex : TEXCOORD0; // UV座標
};

// 出力構造体
struct VSOutput
{
    float4 pos : SV_POSITION; // 画面上の位置
    float2 tex : TEXCOORD0; // UV座標
};

// パススルー頂点シェーダー
VSOutput main(VSInput input)
{
    VSOutput output;
    output.pos = float4(input.pos, 1.0f);
    output.tex = input.tex;
    return output;
}