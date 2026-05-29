#include "Common.hlsli"

// テクスチャリソース
Texture2D g_ColorMap : register(t0);
Texture2D g_NormalMap : register(t1);
Texture2D g_HeightMap : register(t2);
Texture2D g_AOMap : register(t3);


// 定数
static const float3 AMBIENT_COLOR = float3(0.05f, 0.05f, 0.05f);
static const float LIGHT_INTENSITY = 2.0f;
static const float DRIP_SPEED = 0.5f; // 流れの速度
static const float SPECULAR_POWER = 32.0f; // 反射の鋭さ
static const float WET_DARKENING = 0.6f; // 濡れた部分の色沈み込み係数

// ★追加：プロシージャル水滴生成関数
float GetDripMask(float2 uv, float time)
{
    // UVを縦に分割して複数の筋を作る (12.0f で筋の数を調整)
    float2 grid = float2(uv.x * 12.0f, uv.y);
    float column = floor(grid.x);
    
    // 列ごとに時間をずらしてランダム感を出す
    float offset = frac(sin(column) * 43758.5453f);
    float t = frac(time * DRIP_SPEED + offset);
    
    // 水滴の形状を計算（Y軸方向に落ちる動き）
    float drip = smoothstep(0.92f, 1.0f, sin(grid.y * 2.0f - t * 10.0f));
    
    // 横幅の広がりを制限（筋の太さを調整）
    drip *= smoothstep(0.1f, 0.2f, abs(frac(grid.x) - 0.5f));
    
    return drip;
}

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    float3 N = normalize(input.wNormal);
    float3 L = normalize(g_TorchPos - input.wPos);
    float3 V = normalize(g_CameraPos - input.wPos);
    float dist = length(g_TorchPos - input.wPos);
    
    // ライトの減衰
    float attenuation = smoothstep(g_LightRange, 0.0f, dist);

    // 基本ライティング
    float diffuse = abs(dot(N, L));
    float4 color = g_ColorMap.Sample(g_Sampler, input.Tex);
    float ao = g_AOMap.Sample(g_Sampler, input.Tex).r;
    
    // ★水滴（プロシージャル生成）計算
    float dripMask = GetDripMask(input.Tex, g_Time);
    
    // 1. 濡れによる色の沈み込み
    color.rgb *= lerp(1.0f, WET_DARKENING, dripMask);

    // 2. スペキュラハイライト（濡れた表面の光沢）
    float3 H = normalize(L + V);
    float specularIntensity = pow(max(dot(N, H), 0.0f), SPECULAR_POWER);
    float3 specular = g_LightColor * specularIntensity * dripMask * attenuation * LIGHT_INTENSITY;

    // 最終合成
    float3 ambient = AMBIENT_COLOR * color.rgb * ao;
    float3 light = color.rgb * g_LightColor * diffuse * attenuation * LIGHT_INTENSITY;
    
    return float4(ambient + light + specular, 1.0f);
}