// Particle.hlsli

cbuffer GSBuffer : register(b0)
{
    matrix View;
    matrix Projection;
    float3 CameraPos;
    float padding;
};

// ★ SIZE を TEXCOORD1 に変更
struct VS_INPUT
{
    float3 Pos : POSITION;
    float Size : TEXCOORD1;
    float4 Color : COLOR;
};

// ★ SIZE を TEXCOORD1 に変更
struct GS_INPUT
{
    float3 Pos : POSITION;
    float Size : TEXCOORD1;
    float4 Color : COLOR;
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float2 Tex : TEXCOORD0;
    float4 Color : COLOR;
};