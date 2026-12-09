#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <SimpleMath.h>
#include <SpriteBatch.h>
#include <array>
#include <cstddef>

// 敵との距離に応じて変化する心電図風UI
class HeartbeatUI
{
public:
    void Initialize(ID3D11Device* device);
    void Update(float dt, float distanceToEnemy);
    void Render(DirectX::SpriteBatch* spriteBatch, float screenWidth, float screenHeight);

private:
    void CreateBlankTexture(ID3D11Device* device);
    void DrawLine(DirectX::SpriteBatch* spriteBatch, DirectX::SimpleMath::Vector2 start,
                  DirectX::SimpleMath::Color color, DirectX::SimpleMath::Vector2 end, float thickness) const;
    float GetWaveValue(float phase) const;

    // 定数パラメータ
    static constexpr int MAX_POINTS = 150;   // 画面に表示する波の解像度
    static constexpr float MAX_DIST = 30.0f; // 危険を感知し始める最大距離
    static constexpr float MIN_DIST = 3.0f;  // 最大危険となる最小距離
    static constexpr float BPM_MIN = 60.0f;  // 安全時の心拍数
    static constexpr float BPM_MAX = 160.0f; // 危険時の心拍数

    // UIのレイアウト設定
    static constexpr float UI_WIDTH = 450.0f;     // UIの横幅
    static constexpr float UI_HEIGHT = 120.0f;    // UIの縦幅
    static constexpr float UI_MARGIN_X = 50.0f;   // 画面右端からのマージン
    static constexpr float UI_MARGIN_Y = 50.0f;   // 画面下端からのマージン
    static constexpr float LINE_THICKNESS = 3.0f; // 波形線の太さ

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture;
    std::array<float, MAX_POINTS> m_waveHistory{}; // 波形履歴（リングバッファ）
    size_t m_headIndex = 0;                        // リングバッファの最古要素インデックス

    // 内部タイマーと状態
    float m_scrollTimer = 0.0f;
    float m_beatTimer = 0.0f;
    DirectX::SimpleMath::Color m_currentColor;
};