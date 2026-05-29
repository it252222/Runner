#ifndef COMMON_HLSLI
#define COMMON_HLSLI

cbuffer TransformBuffer : register(b0)
{
    matrix g_World;
    matrix g_View;
    matrix g_Projection;
};

cbuffer LightBuffer : register(b1)
{
    float3 g_CameraPos;
    float g_ParallaxScale;
    float3 g_TorchPos;
    float g_LightRange;
    float3 g_LightColor;
    float g_Time;
};

struct VS_INPUT
{
    float3 Pos : POSITION;
    float2 Tex : TEXCOORD0;
    float3 Normal : NORMAL;
    float3 Tangent : TANGENT;
};

struct VS_OUTPUT
{
    float4 Pos : SV_POSITION;
    float2 Tex : TEXCOORD0;
    float3 wPos : POSITION;
    float3 wNormal : NORMAL;
    float3 wTangent : TANGENT;
    float3 wBitangent : BITANGENT;
};

// 頂点シェーダー
VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output;
    float4 wPos = mul(float4(input.Pos, 1.0f), g_World);
    output.wPos = wPos.xyz;
    output.Pos = mul(mul(wPos, g_View), g_Projection);
    output.Tex = input.Tex;
    output.wNormal = normalize(mul(input.Normal, (float3x3) g_World));
    output.wTangent = normalize(mul(input.Tangent, (float3x3) g_World));
    output.wBitangent = normalize(cross(output.wNormal, output.wTangent));
    return output;
}

SamplerState g_Sampler : register(s0);

#endif