#include "Common.hlsli"

// テクスチャリソース
Texture2D g_ColorMap : register(t0); // 色画像
Texture2D g_NormalMap : register(t1); // ノーマルマップ;
Texture2D g_HeightMap : register(t2); // 高さマップ;
Texture2D g_AOMap : register(t3); // アンビエントオクルージョンマップ
Texture2D g_DripMap : register(t4); // 水滴マスク画像
Texture2D g_ReflectionMap : register(t5); // 反射画像

// 定数
static const float DRIP_SPEED = 0.5f; // 流れの速度
static const float SPECULAR_POWER = 32.0f; // 反射の鋭さ
static const float WET_DARKENING = 0.6f; // 濡れた部分の色沈み込み係数
static const float WALL_REFLECTIVITY = 0.3f; // 壁の反射率

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // TBN行列の作成
    float3 T = normalize(input.wTangent);
    float3 N = normalize(input.wNormal);
    float3 B = normalize(cross(N, T));
    float3x3 TBN = float3x3(T, B, N);

    // 視差マッピング
    float3 V = normalize(g_CameraPos - input.wPos);
    float2 finalTex = input.Tex;

    // テクスチャのサンプリングとノーマルマップの適用
    float4 color = g_ColorMap.Sample(g_Sampler, finalTex);
    float ao = g_AOMap.Sample(g_Sampler, finalTex).r;
    
    float3 Nmap = g_NormalMap.Sample(g_Sampler, finalTex).xyz * 2.0f - 1.0f;
    N = normalize(mul(Nmap, TBN));

    // 画像から水滴マスクを取得
    float2 dripUV = finalTex;
    //dripUV.y -= g_Time * DRIP_SPEED; // g_TimeはLightBufferから削除したためとりあえず固定値か別手段で渡す必要があります。今回は無効化します
    float dripMask = g_DripMap.Sample(g_Sampler, dripUV).r;
    color.rgb *= lerp(1.0f, WET_DARKENING, dripMask);

    // 1. 環境光
    float3 ambient = color.rgb * g_GlobalLightColor * g_AmbientIntensity * ao;

    // 2. グローバルライト
    float3 L_global = normalize(-g_GlobalLightDir);
    float diffuse_global = max(dot(N, L_global), 0.0f);
    float3 globalLight = color.rgb * g_GlobalLightColor * diffuse_global * g_GlobalLightIntensity;
    
    float3 H_global = normalize(L_global + V);
    float specIntensity_global = pow(max(dot(N, H_global), 0.0f), SPECULAR_POWER);
    float3 specular_global = g_GlobalLightColor * specIntensity_global * dripMask * g_GlobalLightIntensity;

    // 3. ローカルライト
    float3 L_local = normalize(g_LocalLightPos - input.wPos);
    float dist = length(g_LocalLightPos - input.wPos);
    float attenuation = smoothstep(g_LocalLightRange, 0.0f, dist);
    
    if (g_LocalLightType == 1)
    {
        float cosDir = dot(-L_local, normalize(g_LocalLightDir));
        float spotEffect = smoothstep(cos(g_SpotOuterAngle), cos(g_SpotInnerAngle), cosDir);
        attenuation *= spotEffect;
    }
    
    float diffuse_local = max(dot(N, L_local), 0.0f);
    float3 localLight = color.rgb * g_LocalLightColor * diffuse_local * attenuation * g_LocalLightIntensity;
    
    float3 H_local = normalize(L_local + V);
    float specIntensity_local = pow(max(dot(N, H_local), 0.0f), SPECULAR_POWER);
    float3 specular_local = g_LocalLightColor * specIntensity_local * dripMask * attenuation * g_LocalLightIntensity;

    float3 baseLitColor = ambient + globalLight + specular_global + localLight + specular_local;

    // --- 反射処理 ---
    uint screenWidth, screenHeight;
    g_ReflectionMap.GetDimensions(screenWidth, screenHeight);
    
    float3 finalColor = baseLitColor;
    
    // 画面サイズが有効な場合のみ反射を合成
    if (screenWidth > 0 && screenHeight > 0)
    {
        float2 reflectionUV = input.Pos.xy / float2((float) screenWidth, (float) screenHeight);
        float2 distortion = N.xy * 0.02f; // 歪みを少し控えめに (0.05f -> 0.02f)
        float4 reflectionColor = g_ReflectionMap.Sample(g_Sampler, reflectionUV + distortion);

        // もし反射マップが真っ白(未初期化)の場合はブレンドしないようにガード
        // （白すぎるピクセルが混入してホワイトアウトするのを防ぐ）
        float reflLuminance = dot(reflectionColor.rgb, float3(0.299f, 0.587f, 0.114f));
        /*
        if (reflLuminance < 0.95f)
        {
            // タイルに合うように反射率を控えめにする (例: 0.15f など)
            float tileReflectivity = WALL_REFLECTIVITY * 0.5f;
            finalColor = lerp(baseLitColor, reflectionColor.rgb, tileReflectivity);
        }
*/
        // 反射率を固定値でブレンドする
        finalColor = lerp(baseLitColor, reflectionColor.rgb, WALL_REFLECTIVITY);
    }

    return float4(saturate(finalColor), 1.0f);
}