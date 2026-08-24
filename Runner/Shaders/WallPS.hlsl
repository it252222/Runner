#include "Common.hlsli"

// テクスチャリソース
Texture2D g_ColorMap : register(t0); // 色画像
Texture2D g_NormalMap : register(t1); // ノーマルマップ;
Texture2D g_HeightMap : register(t2); // 高さマップ;
Texture2D g_AOMap : register(t3); // アンビエントオクルージョンマップ
Texture2D g_DripMap : register(t4); // 水滴マスク画像
Texture2D g_ReflectionMap : register(t5); // 反射画像

// 定数
static const float3 AMBIENT_COLOR = float3(0.05f, 0.05f, 0.05f); // 環境光
static const float LIGHT_INTENSITY = 2.0f; // 光の強さ
static const float DRIP_SPEED = 0.5f; // 流れの速度
static const float SPECULAR_POWER = 32.0f; // 反射の鋭さ
static const float WET_DARKENING = 0.6f; // 濡れた部分の色沈み込み係数

// 壁の反射率（0.0で反射なし、1.0で鏡）
static const float WALL_REFLECTIVITY = 0.3f;

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // TBN行列の作成
    float3 T = normalize(input.wTangent);
    float3 N = normalize(input.wNormal);
    float3 B = normalize(cross(N, T));
    float3x3 TBN = float3x3(T, B, N);

    // 視差マッピング
    float3 V = normalize(g_CameraPos - input.wPos);
    float3 tangentV = normalize(mul(TBN, V));
    
    float2 finalTex = input.Tex;

    // テクスチャのサンプリングとノーマルマップの適用
    float4 color = g_ColorMap.Sample(g_Sampler, finalTex);
    float ao = g_AOMap.Sample(g_Sampler, finalTex).r;
    
    float3 Nmap = g_NormalMap.Sample(g_Sampler, finalTex).xyz * 2.0f - 1.0f;
    N = normalize(mul(Nmap, TBN));

    // 画像を読み込む座標を用意
    float2 dripUV = finalTex;
    dripUV.y -= g_Time * DRIP_SPEED;
    
    // 画像から水滴マスクを取得
    float dripMask = g_DripMap.Sample(g_Sampler, dripUV).r;

    // 水滴がある部分の色を濃くする
    color.rgb *= lerp(1.0f, WET_DARKENING, dripMask);

    // ライトのライティング計算
    float3 L = normalize(g_TorchPos - input.wPos);
    float dist = length(g_TorchPos - input.wPos);
    
    float attenuation = smoothstep(g_LightRange, 0.0f, dist);
    
    // 凹凸のついた法線を使って光の当たり方を計算
    float diffuse = abs(dot(N, L));
    float3 light = color.rgb * g_LightColor * diffuse * attenuation * LIGHT_INTENSITY;

    // スペキュラの計算
    float3 H = normalize(L + V);
    float specularIntensity = pow(max(dot(N, H), 0.0f), SPECULAR_POWER);
    
    // 水滴がある部分だけハイライトを強く出す
    float3 specular = g_LightColor * specularIntensity * dripMask * attenuation * LIGHT_INTENSITY;

    // 環境光と合成
    float3 ambient = AMBIENT_COLOR * color.rgb * ao;
    float3 baseLitColor = ambient + light + specular;

    uint screenWidth, screenHeight;
    g_ReflectionMap.GetDimensions(screenWidth, screenHeight);
    
    float2 reflectionUV = input.Pos.xy / float2((float) screenWidth, (float) screenHeight);
    
    // 凹凸（ノーマル）に合わせて反射の景色を少し歪ませる
    float2 distortion = N.xy * 0.05f;
    float4 reflectionColor = g_ReflectionMap.Sample(g_Sampler, reflectionUV + distortion);

    // 壁本来の色と、反射した景色をブレンドする
    float3 finalColor = lerp(baseLitColor, reflectionColor.rgb, WALL_REFLECTIVITY);

    return float4(finalColor, 1.0f);
}