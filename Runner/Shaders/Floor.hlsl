#include "Common.hlsli"

Texture2D g_ColorMap : register(t0);
// normal, height, ao ... 
Texture2D g_ReflectionMap : register(t4);
Texture2D g_PuddleMask : register(t5); // ★追加：C++から送られてくるマスク画像

// 定数定義
static const float MAX_REFLECTIVITY = 0.8f; // 水たまりの中心の最大反射率
static const float3 AMBIENT_COLOR = float3(0.05f, 0.05f, 0.05f);
static const float LIGHT_INTENSITY = 2.0f;

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // 1. 床のライティング
    float4 baseColor = g_ColorMap.Sample(g_Sampler, input.Tex);
    float3 N = normalize(input.wNormal);
    float3 L = normalize(g_TorchPos - input.wPos);
    float dist = length(g_TorchPos - input.wPos);
    float attenuation = smoothstep(g_LightRange, 0.0f, dist);
    float diffuse = saturate(dot(N, L));

    float3 ambient = AMBIENT_COLOR * baseColor.rgb;
    float3 litFloor = baseColor.rgb * g_LightColor * diffuse * attenuation * LIGHT_INTENSITY;
    float3 finalFloorColor = ambient + litFloor;

    // 2. 反射映像の取得
    uint screenWidth, screenHeight;
    g_ReflectionMap.GetDimensions(screenWidth, screenHeight);
    float2 reflectionUV = input.Pos.xy / float2((float) screenWidth, (float) screenHeight);
    
    // ★追加：時間と空間（ワールド座標）を使ったサイン波の計算
    // 数字を変えると波の「細かさ」や「速さ」が変わります
    float waveX = sin(input.wPos.x * 5.0f + g_Time * 2.0f);
    float waveZ = cos(input.wPos.z * 5.0f + g_Time * 1.5f);
    float wave = waveX * waveZ; // 複雑な波紋にするために掛け合わせる

    // ★追加：水たまりの部分(maskValue)だけ、反射UVをわずかに歪ませる
    // 0.01f の部分を大きくすると波が激しくなります
    float maskValue = g_PuddleMask.Sample(g_Sampler, input.Tex).r;
    float2 distortion = float2(wave, wave) * 0.01f * maskValue;
    
    reflectionUV += distortion; // 計算した歪みをUVに足す！

    float4 reflectionColor = g_ReflectionMap.Sample(g_Sampler, reflectionUV);

    // =========================================================
    // 3. ★修正：水たまりマスクを使った自然なブレンド
    // =========================================================
    
    // マスクテクスチャの色（r, g, bどれでも同じなのでr成分）を取得 (0.0=黒, 1.0=白)
    maskValue = g_PuddleMask.Sample(g_Sampler, input.Tex).r;

    // 現在のピクセルの最終的な反射率を計算（黒いところは反射率0になる）
    float currentReflectivity = MAX_REFLECTIVITY * maskValue;

    // 床の色と反射映像を混ぜる
    float3 finalColor = lerp(finalFloorColor, reflectionColor.rgb, currentReflectivity);

    // 水たまりの部分は本来の床の色よりも少し暗くなる（水に濡れた表現）
    finalColor = lerp(finalColor, finalColor * 0.5f, maskValue * 0.5f);

    return float4(finalColor, 1.0f);
}