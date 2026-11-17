#pragma once
#include "GameContext.h"
#include "Button.h"
#include "TextRenderer.h"
#include <vector>
#include <memory>
#include <wrl/client.h>

// タイトル画面クラス
class Title
{
private:
    // UIレイアウト・アニメーション定数
    static constexpr int BUTTON_WIDTH = 300;   // ボタン幅
    static constexpr int BUTTON_HEIGHT = 60;   // ボタン高さ
    static constexpr int BUTTON_MARGIN_Y = 20; // ボタン縦マージン

    static constexpr float BAND_ANGLE_DEG = 40.0f;   // 帯角度
    static constexpr float BAND_WIDTH = 150.0f;      // 帯幅
    static constexpr float BAND_X_RATIO = 0.75f;     // 帯X座標比率
    static constexpr float BAND_Y_RATIO = 0.5f;      // 帯Y座標比率
    static constexpr float BAND_HEIGHT_RATIO = 2.0f; // 帯高さ比率

    static constexpr float LOGO_POS_X = 100.0f; // ロゴX座標
    static constexpr float LOGO_POS_Y = 150.0f; // ロゴY座標
    static constexpr float LOGO_SCALE = 1.0f;   // ロゴスケール

    static constexpr float TRANSITION_SPEED_FADE = 2.0f;   // フェード遷移速度
    static constexpr float TRANSITION_SPEED_EXPAND = 4.0f; // 拡大遷移速度
    static constexpr float EASE_POWER = 3.0f;              // イージング累乗

    static constexpr float BAND_COLOR_R = 0.0f;  // 帯色R
    static constexpr float BAND_COLOR_G = 0.85f; // 帯色G
    static constexpr float BAND_COLOR_B = 1.0f;  // 帯色B
    static constexpr float BAND_COLOR_A = 1.0f;  // 帯色A

    static constexpr float LOGO_COLOR_R = 0.80f; // ロゴ色R
    static constexpr float LOGO_COLOR_G = 0.0f;  // ロゴ色G
    static constexpr float LOGO_COLOR_B = 0.0f;  // ロゴ色B
    static constexpr float LOGO_COLOR_A = 1.0f;  // ロゴ色A

    static constexpr float TRANSITION_COLOR_R = 0.0f;  // 遷移色R
    static constexpr float TRANSITION_COLOR_G = 0.85f; // 遷移色G
    static constexpr float TRANSITION_COLOR_B = 1.0f;  // 遷移色B
    static constexpr float TRANSITION_COLOR_A = 1.0f;  // 遷移色A

    static constexpr int WHITE_TEXTURE_DIM = 1;                 // 白テクスチャ寸法
    static constexpr uint32_t WHITE_TEXTURE_COLOR = 0xFFFFFFFF; // 白テクスチャ色値

    // 画面遷移のアニメーション状態
    enum class TransitionState
    {
        None,             // 通常時
        ExpandHorizontal, // 左右に拡大中
        ExpandVertical,   // 上下に拡大中
        FadeToBlack       // 黒へフェードアウト中
    };

    TransitionState m_transitionState = TransitionState::None; // 遷移状態
    float m_transitionProgress = 0.0f;                         // 遷移進行度
    int m_clickedIndex = -1;                                   // クリックされたボタンインデックス
    RECT m_startRect = {0, 0, 0, 0};                           // 遷移開始矩形

public:
    void Initialize(GameContext& context, TextRenderer* textRenderer);
    void Update(GameContext& context);
    void Render(GameContext& context, TextRenderer* textRenderer, TextRenderer* titleTextRenderer);

    bool IsTutorialClicked() const
    {
        return m_tutorialClicked;
    }
    bool IsStartClicked() const
    {
        return m_startClicked;
    }
    bool IsSettingsClicked() const
    {
        return m_settingsClicked;
    }
    bool IsEditClicked() const
    {
        return m_editClicked;
    }
    bool IsExitClicked() const
    {
        return m_exitClicked;
    }

    void ResetSettingsClicked()
    {
        m_settingsClicked = false;
    }

private:
    void CreateBlankTexture(ID3D11Device* device);

    std::vector<Button> m_buttons; // ボタンリスト
    int m_selectedIndex = 0;       // 選択中インデックス

    bool m_tutorialClicked = false; // チュートリアルクリックフラグ
    bool m_startClicked = false;    // スタートクリックフラグ
    bool m_settingsClicked = false; // 設定クリックフラグ
    bool m_editClicked = false;     // エディタクリックフラグ
    bool m_exitClicked = false;     // 終了クリックフラグ

    bool m_prevUp = false;        // 前フレーム上入力状態
    bool m_prevDown = false;      // 前フレーム下入力状態
    bool m_prevEnter = false;     // 前フレーム決定入力状態
    bool m_prevLeftClick = false; // 前フレーム左クリック状態
    int m_prevMouseY = 0;         // 前フレームマウスY座標

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture; // 白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // スプライトバッチ
    std::unique_ptr<DirectX::CommonStates> m_states;                 // コモンステート
};