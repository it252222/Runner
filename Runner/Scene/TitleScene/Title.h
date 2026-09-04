#pragma once
#include "GameContext.h"
#include "Button.h"
#include "TextRenderer.h"
#include <vector>
#include <memory>
#include <wrl/client.h>

// タイトル画面のUI管理・描画を行うクラス
class Title
{
private:
    // --- UIレイアウト・アニメーション用の定数 ---
    static constexpr int BUTTON_WIDTH = 300;
    static constexpr int BUTTON_HEIGHT = 60;
    static constexpr int BUTTON_MARGIN_Y = 20;

    static constexpr float BAND_ANGLE_DEG = 40.0f;
    static constexpr float BAND_WIDTH = 150.0f;
    static constexpr float BAND_X_RATIO = 0.75f;
    static constexpr float BAND_Y_RATIO = 0.5f;
    static constexpr float BAND_HEIGHT_RATIO = 2.0f;

    static constexpr float LOGO_POS_X = 100.0f;
    static constexpr float LOGO_POS_Y = 150.0f;
    static constexpr float LOGO_SCALE = 1.0f;

    static constexpr float TRANSITION_SPEED_FADE = 2.0f;
    static constexpr float TRANSITION_SPEED_EXPAND = 4.0f;
    static constexpr float EASE_POWER = 3.0f;

    // 画面遷移のアニメーション状態
    enum class TransitionState
    {
        None,             // 通常時
        ExpandHorizontal, // 左右に拡大中
        ExpandVertical,   // 上下に拡大中
        FadeToBlack       // 黒へフェードアウト中
    };

    TransitionState m_transitionState = TransitionState::None;
    float m_transitionProgress = 0.0f;
    int m_clickedIndex = -1;
    RECT m_startRect = {0, 0, 0, 0};

public:
    // 初期化処理
    void Initialize(GameContext& context, TextRenderer* textRenderer);

    // 更新処理
    void Update(GameContext& context);

    // 描画処理
    void Render(GameContext& context, TextRenderer* textRenderer, TextRenderer* titleTextRenderer);

    // 決定フラグのゲッター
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

    // 設定ボタンのフラグリセット
    void ResetSettingsClicked()
    {
        m_settingsClicked = false;
    }

private:
    // 単色テクスチャの生成
    void CreateBlankTexture(ID3D11Device* device);

    std::vector<Button> m_buttons;
    int m_selectedIndex = 0;

    bool m_startClicked = false;
    bool m_settingsClicked = false;
    bool m_editClicked = false;
    bool m_exitClicked = false;

    bool m_prevUp = false;
    bool m_prevDown = false;
    bool m_prevEnter = false;
    bool m_prevLeftClick = false;
    int m_prevMouseY = 0;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<DirectX::CommonStates> m_states;
};