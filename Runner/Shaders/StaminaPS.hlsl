cbuffer StaminaBuffer : register(b0)
{
    float ratio; // スタミナの残量割合 
    int isExhausted; // スタミナ枯渇状態かどうか
    float2 padding; // パディング
};

float4 main(float4 pos : SV_POSITION, float2 tex : TEXCOORD0) : SV_TARGET
{
    // 境界の上下左右にいるかを判定
    float isBorderX = step(tex.x, 0.02f) + step(0.98f, tex.x);
    float isBorderY = step(tex.y, 0.1f) + step(0.9f, tex.y);
    float isBorder = saturate(isBorderX + isBorderY);

    // UVのX座標がスタミナ割合以下なら 
    float isInsideBar = step(tex.x, ratio);

    // 枯渇状態のときの赤色、通常時の緑色を lerp で選択
    float4 normalColor = float4(0.2f, 0.8f, 0.2f, 0.9f); // 緑色（通常時）
    float4 exhaustedColor = float4(0.8f, 0.2f, 0.2f, 0.9f); // 赤色（ペナルティ中）
    float4 barColor = lerp(normalColor, exhaustedColor, float(isExhausted));

    // スタミナ消費部分の色：半透明の暗いグレー
    float4 emptyColor = float4(0.2f, 0.2f, 0.2f, 0.5f);

    // ゲージ内なら barColor、ゲージ外なら emptyColor を選択
    float4 contentColor = lerp(emptyColor, barColor, isInsideBar);

    // 最終的な色の合成
    float4 whiteBorder = float4(1.0f, 1.0f, 1.0f, 1.0f);
    float4 finalColor = lerp(contentColor, whiteBorder, isBorder);

    return finalColor;
}