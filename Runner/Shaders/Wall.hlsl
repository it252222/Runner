#include "Common.hlsli"

// テクスチャリソース
Texture2D g_ColorMap : register(t0);    // 色画像
Texture2D g_NormalMap : register(t1);   // ノーマルマップ;
Texture2D g_HeightMap : register(t2);   // 高さマップ;
Texture2D g_AOMap : register(t3);       // アンビエントオクルージョンマップ


// 定数
static const float3 AMBIENT_COLOR = float3(0.05f, 0.05f, 0.05f);    // 環境光
static const float LIGHT_INTENSITY = 2.0f;          // 光の強さ
static const float DRIP_SPEED = 0.5f;               // 流れの速度
static const float SPECULAR_POWER = 32.0f;          // 反射の鋭さ
static const float WET_DARKENING = 0.6f;            // 濡れた部分の色沈み込み係数

// プロシージャル水滴生成関数   
// TODO :: ※後で画像ベースで作り直すように
float GetDripMask(float2 uv, float time)
{
    // UVを縦に分割して複数の筋を作る
    float2 grid = float2(uv.x * 12.0f, uv.y);
    float column = floor(grid.x);
    
    // 列ごとに時間をずらしてランダム感を出す
    float offset = frac(sin(column) * 43758.5453f);
    float t = frac(time * DRIP_SPEED + offset);
    
    // 水滴の形状を計算
    float drip = smoothstep(0.92f, 1.0f, sin(grid.y * 2.0f - t * 10.0f));
    
    // 横幅の広がりを制限
    drip *= smoothstep(0.1f, 0.2f, abs(frac(grid.x) - 0.5f));
    
    return drip;
}

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // TBN行列の作成
    // 頂点シェーダーからベクトルを正規化
    float3 T = normalize(input.wTangent);
    float3 N = normalize(input.wNormal);
    float3 B = normalize(cross(N, T)); // 従法線を計算
    float3x3 TBN = float3x3(T, B, N);

    // 視差マッピング
    float3 V = normalize(g_CameraPos - input.wPos);
    float3 tangentV = normalize(mul(TBN, V));
    
    // 高さの取得
    float height = g_HeightMap.Sample(g_Sampler, input.Tex).r;
    
    // カメラからのずれの計算
    float2 uvOffset = tangentV.xy * (height * g_ParallaxScale);
    float2 finalTex = input.Tex - uvOffset;

    // テクスチャのサンプリングとノーマルマップの適用
    float4 color = g_ColorMap.Sample(g_Sampler, finalTex);
    float ao = g_AOMap.Sample(g_Sampler, finalTex).r;
    
    // ノーマルマップから法線の向きを取り出し、ワールド空間に変換する
    float3 Nmap = g_NormalMap.Sample(g_Sampler, finalTex).xyz * 2.0f - 1.0f;
    N = normalize(mul(Nmap, TBN));

    // 水滴計算
    float dripMask = GetDripMask(finalTex, g_Time);
    color.rgb *= lerp(1.0f, WET_DARKENING, dripMask);

    // ライト（松明）のライティング計算
    float3 L = normalize(g_TorchPos - input.wPos);
    float dist = length(g_TorchPos - input.wPos);
    
    float attenuation = smoothstep(g_LightRange, 0.0f, dist);
    
    // 凹凸のついた法線を使って光の当たり方を計算
    float diffuse = abs(dot(N, L));
    float3 light = color.rgb * g_LightColor * diffuse * attenuation * LIGHT_INTENSITY;

    // スペキュラの計算
    float3 H = normalize(L + V);
    float specularIntensity = pow(max(dot(N, H), 0.0f), SPECULAR_POWER);
    float3 specular = g_LightColor * specularIntensity * dripMask * attenuation * LIGHT_INTENSITY;

    // 環境光と合成
    float3 ambient = AMBIENT_COLOR * color.rgb * ao;
    
    return float4(ambient + light + specular, 1.0f);
}