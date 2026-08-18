#pragma once
#include "GameContext.h"
#include "Button.h"
#include "TextRenderer.h"
#include <vector>
#include <memory>
#include <wrl/client.h>

// タイトル画面の管理・描画を行うクラス
class Title
{
private:
    // UIレイアウト用の定数
    static constexpr int BUTTON_WIDTH = 300;   // ボタンの固定幅
    static constexpr int BUTTON_HEIGHT = 60;   // ボタンの固定高さ
    static constexpr int BUTTON_MARGIN_Y = 20; // ボタン同士の縦の隙間

    static constexpr float BAND_ANGLE_DEG = 40.0f; // 右側にある斜めの帯の角度
    static constexpr float BAND_WIDTH = 150.0f;    // 斜めの帯の太さ

    // 画面遷移のアニメーション状態
    enum class TransitionState
    {
        None,             // 通常時
        ExpandHorizontal, // 左右に拡大中
        ExpandVertical,   // 上下に拡大中
        FadeToBlack       // 黒へフェードアウト中
    };
    TransitionState m_transitionState = TransitionState::None;
    float m_transitionProgress = 0.0f; // アニメーションの進行度(0.0f ～ 1.0f)
    int m_clickedIndex = -1;           // 選ばれたボタン
    RECT m_startRect = {0, 0, 0, 0};   // 拡大を開始する基準の矩形

public:
    // 初期化処理
    void Initialize(GameContext& context, TextRenderer* textRenderer);

    // 更新処理
    void Update(GameContext& context);

    // 描画処理
    void Render(GameContext& context, TextRenderer* textRenderer, TextRenderer* titleTextRenderer);

    // 決定フラグのゲッター群
    bool IsStartClicked() const
    {
        return m_startClicked;
    }
    bool IsEditClicked() const
    {
        return m_editClicked;
    }
    bool IsExitClicked() const
    {
        return m_exitClicked;
    }

private:
    // 単色テクスチャの生成
    void CreateBlankTexture(ID3D11Device* device);

    std::vector<Button> m_buttons; // UIボタンのリスト
    int m_selectedIndex = 0;       // 現在選択されているボタンのインデックス

    bool m_startClicked = false; // スタート決定フラグ
    bool m_editClicked = false;  // エディタ決定フラグ
    bool m_exitClicked = false;  // 終了決定フラグ

    bool m_prevUp = false;        // 前フレームの入力状態（上）
    bool m_prevDown = false;      // 前フレームの入力状態（下）
    bool m_prevEnter = false;     // 前フレームの入力状態（決定）
    bool m_prevLeftClick = false; // 前フレームの入力状態（左クリック）
    int m_prevMouseY = 0;         // 前フレームのマウスY座標

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture; // 描画用の白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // スプライトバッチ
    std::unique_ptr<DirectX::CommonStates> m_states;                 // 描画ステート管理
};