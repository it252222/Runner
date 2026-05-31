#include "Common.hlsli"

Texture2D g_ColorMap : register(t0);        // 色画像
Texture2D g_NormalMap : register(t1);       // ノーマルマップ
Texture2D g_HeightMap : register(t2);       // 高さマップ
Texture2D g_AOMap : register(t3);           // アンビエントオクルージョンマップ
Texture2D g_ReflectionMap : register(t4);   // 反射画像
Texture2D g_PuddleMask : register(t5);      // 水たまりの形マップ

// 定数定義
static const float MAX_REFLECTIVITY = 0.8f; // 水たまりの中心の最大反射率
static const float3 AMBIENT_COLOR = float3(0.05f, 0.05f, 0.05f);    // 環境光
static const float LIGHT_INTENSITY = 2.0f;  // 光の強さ
static const float WAVE_SPEED = 5.0f;

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // 床のライティング
    // 本来の色の取得
    float4 baseColor = g_ColorMap.Sample(g_Sampler, input.Tex);
    
    // 方向ベクトルの計算
    float3 N = normalize(input.wNormal);
    float3 L = normalize(g_TorchPos - input.wPos);
    
    // 距離の計算
    float dist = length(g_TorchPos - input.wPos);
    float attenuation = smoothstep(g_LightRange, 0.0f, dist);
    
    // 光の当たり方の計算
    float diffuse = saturate(dot(N, L));

    // 環境光と光源からの光の合成
    float3 ambient = AMBIENT_COLOR * baseColor.rgb;
    float3 litFloor = baseColor.rgb * g_LightColor * diffuse * attenuation * LIGHT_INTENSITY;
    float3 finalFloorColor = ambient + litFloor;

    // 反射映像の取得
    uint screenWidth, screenHeight;
    g_ReflectionMap.GetDimensions(screenWidth, screenHeight);
    float2 reflectionUV = input.Pos.xy / float2((float) screenWidth, (float) screenHeight);
    
    // 時間と空間を使ったサイン波の計算
    float waveX = sin(input.wPos.x * WAVE_SPEED + g_Time * 2.0f);
    float waveZ = cos(input.wPos.z * WAVE_SPEED + g_Time * 1.5f);
    float wave = waveX * waveZ; // 波を掛け合わせる

    // 水たまりの部分だけ、反射UVを歪ませる
    float maskValue = g_PuddleMask.Sample(g_Sampler, input.Tex).r;
    float2 distortion = float2(wave, wave) * 0.01f * maskValue;
    
    reflectionUV += distortion;

    // 歪ませた景色の取得
    float4 reflectionColor = g_ReflectionMap.Sample(g_Sampler, reflectionUV);

    // 水たまりマスクを使ったブレンド
    // マスクテクスチャの色を取得
    maskValue = g_PuddleMask.Sample(g_Sampler, input.Tex).r;

    // 現在のピクセルの最終的な反射率を計算
    float currentReflectivity = MAX_REFLECTIVITY * maskValue;

    // 床の色と反射映像を混ぜる
    float3 finalColor = lerp(finalFloorColor, reflectionColor.rgb, currentReflectivity);

    // 水たまりの部分は本来の床の色よりも少し暗くなる（水に濡れた表現）
    finalColor = lerp(finalColor, finalColor * 0.5f, maskValue * 0.5f);

    return float4(finalColor, 1.0f);
}