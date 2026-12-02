#include "pch.h"
#include "HeartbeatUI.h"
#include <algorithm>
#include <cmath>

/**
 * @brief 心電図UIの初期化処理
 *
 * @param device Direct3Dデバイス
 */
void HeartbeatUI::Initialize(ID3D11Device* device)
{
    CreateBlankTexture(device);

    // 初期データでバッファを平坦な波形で埋めておく
    for (int i = 0; i < MAX_POINTS; ++i)
    {
        m_waveHistory.push_back(0.0f);
    }
    m_currentColor = DirectX::SimpleMath::Color(0.0f, 1.0f, 0.0f, 1.0f);
}

/**
 * @brief 心電図UIの更新処理
 *
 * @param dt 前フレームからの経過時間
 * @param distanceToEnemy 最も近い敵との距離
 */
void HeartbeatUI::Update(float dt, float distanceToEnemy)
{
    // 危険度算出
    float danger = 1.0f - std::clamp((distanceToEnemy - MIN_DIST) / (MAX_DIST - MIN_DIST), 0.0f, 1.0f);

    // 危険度に応じた色の補間
    DirectX::SimpleMath::Color safeColor(0.0f, 1.0f, 0.0f, 1.0f);
    DirectX::SimpleMath::Color dangerColor(1.0f, 0.05f, 0.05f, 1.0f);
    m_currentColor = DirectX::SimpleMath::Color::Lerp(safeColor, dangerColor, danger);

    // 危険度に応じた心拍数の計算
    float bpm = std::lerp(BPM_MIN, BPM_MAX, danger);
    float bps = bpm / 60.0f;

    m_scrollTimer += dt;
    const float TIME_PER_POINT = 1.0f / 60.0f;

    // 波形を生成・スクロール
    while (m_scrollTimer >= TIME_PER_POINT)
    {
        m_scrollTimer -= TIME_PER_POINT;
        m_beatTimer += TIME_PER_POINT * bps;

        if (m_beatTimer >= 1.0f)
        {
            m_beatTimer -= 1.0f;
        }

        float waveValue = GetWaveValue(m_beatTimer);
        // 危険度が高い時ほど波形にノイズを混ぜる
        float noise = (static_cast<float>(rand()) / RAND_MAX - 0.5f) * 0.1f * danger;

        m_waveHistory.push_back(waveValue + noise);

        if (m_waveHistory.size() > MAX_POINTS)
        {
            m_waveHistory.pop_front();
        }
    }
}

/**
 * @brief 心電図UIの描画処理
 *
 * @param spriteBatch 2D描画用のスプライトバッチ
 * @param screenWidth 画面の横幅
 * @param screenHeight 画面の縦幅
 */
void HeartbeatUI::Render(DirectX::SpriteBatch* spriteBatch, float screenWidth, float screenHeight)
{
    // 配置の計算
    float startX = screenWidth - UI_WIDTH - UI_MARGIN_X;
    float startY = screenHeight - UI_HEIGHT * 0.5f - UI_MARGIN_Y;
    float pointSpacing = UI_WIDTH / static_cast<float>(MAX_POINTS - 1);

    // 点を線で結ぶ
    for (size_t i = 0; i < m_waveHistory.size() - 1; ++i)
    {
        float x1 = startX + i * pointSpacing;
        float y1 = startY - (m_waveHistory[i] * UI_HEIGHT * 0.5f);

        float x2 = startX + (i + 1) * pointSpacing;
        float y2 = startY - (m_waveHistory[i + 1] * UI_HEIGHT * 0.5f);

        // 古いデータほど透明にしてオシロスコープの残像感を出す
        float alpha = static_cast<float>(i) / static_cast<float>(MAX_POINTS);
        DirectX::SimpleMath::Color drawColor = m_currentColor;
        drawColor.w *= alpha;

        DrawLine(spriteBatch, DirectX::SimpleMath::Vector2(x1, y1), DirectX::SimpleMath::Vector2(x2, y2), drawColor, LINE_THICKNESS);
    }
}

/**
 * @brief 進行度に応じた心電図の波形をシミュレートして返す
 *
 * @param phase 進行度
 * @return float 波形の高さ
 */
float HeartbeatUI::GetWaveValue(float phase)
{
    if (phase < 0.05f)
    {
        return 0.0f;
    }
    if (phase < 0.10f)
    {
        return -0.2f * ((phase - 0.05f) / 0.05f);
    }
    if (phase < 0.15f)
    {
        return -0.2f + 1.2f * ((phase - 0.10f) / 0.05f);
    }
    if (phase < 0.20f)
    {
        return 1.0f - 1.3f * ((phase - 0.15f) / 0.05f);
    }
    if (phase < 0.25f)
    {
        return -0.3f + 0.3f * ((phase - 0.20f) / 0.05f);
    }

    if (phase > 0.35f && phase < 0.45f)
    {
        float t = (phase - 0.35f) / 0.1f;
        return std::sin(t * DirectX::XM_PI) * 0.15f;
    }

    return 0.0f;
}

/**
 * @brief 2点間を指定した太さの線で結んで描画する
 *
 * @param spriteBatch スプライトバッチ
 * @param start 始点座標
 * @param end 終点座標
 * @param color 線の色
 * @param thickness 線の太さ
 */
void HeartbeatUI::DrawLine(DirectX::SpriteBatch* spriteBatch, DirectX::SimpleMath::Vector2 start, DirectX::SimpleMath::Vector2 end, DirectX::SimpleMath::Color color, float thickness)
{
    DirectX::SimpleMath::Vector2 diff = end - start;
    float length = diff.Length();
    float angle = std::atan2(diff.y, diff.x);

    // テクスチャを引き伸ばし回転させて直線を描画する
    spriteBatch->Draw(m_blankTexture.Get(), start, nullptr, color, angle, DirectX::SimpleMath::Vector2(0.0f, 0.5f),
                      DirectX::SimpleMath::Vector2(length, thickness), DirectX::SpriteEffects_None, 0.0f);
}

/**
 * @brief 線描画用の1x1ピクセル白テクスチャを生成する
 *
 * @param device Direct3Dデバイス
 */
void HeartbeatUI::CreateBlankTexture(ID3D11Device* device)
{
    uint32_t pixel = 0xFFFFFFFF;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = 1;
    desc.Height = 1;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA initData = {&pixel, sizeof(uint32_t), 0};

    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
    device->CreateTexture2D(&desc, &initData, tex.GetAddressOf());
    device->CreateShaderResourceView(tex.Get(), nullptr, m_blankTexture.ReleaseAndGetAddressOf());
}