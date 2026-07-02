cbuffer StaminaBuffer : register(b0)
{
    float ratio; // スタミナの割合 (0.0 ~ 1.0)
    int isExhausted; // スタミナ枯渇（ペナルティ中）フラグ
    float2 padding;
};

float4 main(float4 pos : SV_POSITION, float2 tex : TEXCOORD0) : SV_TARGET
{
    // UIの端っこ（UV座標の端）を判定して、白い枠線を描画する
    if (tex.x < 0.02 || tex.x > 0.98 || tex.y < 0.1 || tex.y > 0.9)
    {
        return float4(1.0f, 1.0f, 1.0f, 1.0f); // 白い枠
    }
    
    // UVのX座標がスタミナ残量以下なら、状態に応じた色でゲージを描画する
    if (tex.x <= ratio)
    {
        if (isExhausted == 1)
        {
            // ペナルティ中は赤色
            return float4(0.8f, 0.2f, 0.2f, 0.9f);
        }
        else
        {
            // 通常時（ダッシュ可能）は緑色
            return float4(0.2f, 0.8f, 0.2f, 0.9f);
        }
    }
    
    // 消費された部分（スタミナが減った部分）は半透明の暗いグレーにする
    return float4(0.2f, 0.2f, 0.2f, 0.5f);
}