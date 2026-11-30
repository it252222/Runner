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
    // 画面上の位置を計算
    VSOutput output;
    output.pos = float4(input.pos, 1.0f);
    // UV座標をそのまま出力
    output.tex = input.tex;
    // 出力を返す
    return output;
}