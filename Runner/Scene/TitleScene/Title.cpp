#include "pch.h"
#include "Title.h"
#include "InputManager.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <cmath>
#include <algorithm>
#include <utility>

/**
 * @brief タイトル画面の初期化、ボタンの配置計算、およびリソースの準備を行います。
 *
 * @param context ゲーム全体の共有データを保持するゲームコンテキスト
 * @param textRenderer ボタン用テキストを描画するためのレンダラー
 */
void Title::Initialize(GameContext& context, TextRenderer* /*textRenderer*/)
{
    // Direct3Dのデバイスおよびデバイスコンテキストを取得
    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    // 2Dスプライト描画用のバッチを初期化
    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context3D);

    // 画面や背景描画に用いる共有の単色白テクスチャを取得
    m_blankTexture = ResourceManager::GetInstance().GetWhiteTexture(device);

    // 画面の出力サイズから画面幅と高さを算出
    auto outputSize = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(outputSize.right - outputSize.left);
    float screenH = static_cast<float>(outputSize.bottom - outputSize.top);

    // タイトル画面に表示するメニューボタンの名称リストを構築
    std::vector<std::wstring> btnNames;
    btnNames.reserve(5);
    btnNames.push_back(L"チュートリアル");
    btnNames.push_back(L"スタート");
    btnNames.push_back(L"設定");

#ifdef _DEBUG
    // デバッグビルド時のみステージエディタへのボタンを追加
    btnNames.push_back(L"エディタ");
#endif

    btnNames.push_back(L"終了");

    m_buttons.reserve(btnNames.size());
    RECT initialRect = {0, 0, BUTTON_WIDTH, BUTTON_HEIGHT};
    for (const auto& name : btnNames)
    {
        Button btn;
        btn.Initialize(initialRect, name);
        m_buttons.push_back(std::move(btn));
    }

    // 現在の画面サイズに合わせてボタンレイアウトを初期計算
    UpdateButtonLayout(screenW, screenH);

    // 初期状態では一番上のボタンを選択状態にする
    m_selectedIndex = 0;
}

/**
 * @brief 画面解像度に応じて各ボタンの矩形とスケールを更新する
 */
void Title::UpdateButtonLayout(float screenW, float screenH)
{
    if (screenW <= 0.0f || screenH <= 0.0f)
        return;

    m_lastScreenW = screenW;
    m_lastScreenH = screenH;

    // 全体の基準となるUIスケール
    float uiScale = std::min(screenW / 1280.0f, screenH / 720.0f);

    // 画面の下半分をボタン領域として使う
    float availableHeight = screenH * 0.45f;
    int numButtons = static_cast<int>(m_buttons.size());
    if (numButtons <= 0)
        return;

    // 項目数と画面サイズからボタンの高さを動的に決定
    float dynamicBtnHeight = availableHeight / (numButtons * 1.3f);
    float dynamicMargin = dynamicBtnHeight * 0.3f;
    float dynamicBtnWidth = static_cast<float>(BUTTON_WIDTH) * uiScale; // 幅は画面サイズ比

    // ボタンのテキストスケールを高さから逆算
    float buttonTextScale = dynamicBtnHeight / static_cast<float>(BUTTON_HEIGHT);

    // ボタンの配置開始位置
    float startY = screenH * 0.5f;
    constexpr float rotRad = DirectX::XMConvertToRadians(BAND_ANGLE_DEG);
    float tanRot = std::tan(rotRad);

    for (int i = 0; i < numButtons; ++i)
    {
        float btnCenterY = startY + (dynamicBtnHeight * 0.5f);
        float dy = btnCenterY - (screenH * BAND_Y_RATIO);
        float bandX = (screenW * BAND_X_RATIO) - (dy * tanRot);

        int rightEdge = static_cast<int>(bandX);
        int startX = rightEdge - static_cast<int>(dynamicBtnWidth);

        RECT rect = {startX, static_cast<int>(startY), rightEdge, static_cast<int>(startY + dynamicBtnHeight)};
        m_buttons[i].SetRect(rect);

        // 計算したスケールをボタンにセット
        m_buttons[i].SetScale(buttonTextScale);

        startY += dynamicBtnHeight + dynamicMargin;
    }
}

/**
 * @brief タイトル画面の毎フレームの更新処理
 *
 * @param context ゲーム全体の共有データを保持するゲームコンテキスト
 */
void Title::Update(GameContext& context)
{
    // 前フレームからの経過時間を取得
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    // 画面遷移アニメーションが進行中の場合の処理
    if (m_transitionState != TransitionState::None)
    {
        // 状態に応じてトランジションの速度係数を切り替える
        float speed =
            (m_transitionState == TransitionState::FadeToBlack) ? TRANSITION_SPEED_FADE : TRANSITION_SPEED_EXPAND;
        m_transitionProgress += dt * speed;

        // アニメーションがに達した場合のフェーズ切り替え
        if (m_transitionProgress >= 1.0f)
        {
            m_transitionProgress = 0.0f;

            if (m_transitionState == TransitionState::ExpandHorizontal)
                m_transitionState = TransitionState::ExpandVertical;
            else if (m_transitionState == TransitionState::ExpandVertical)
                m_transitionState = TransitionState::FadeToBlack;
            else if (m_transitionState == TransitionState::FadeToBlack)
            {
                // フェードアウト完了時に、どのボタンが押されたかに応じて対応するフラグを立てる
                const std::wstring& clickedText = m_buttons[m_clickedIndex].GetText();

                if (clickedText == L"チュートリアル")
                {
                    m_tutorialClicked = true;
                }
                else if (clickedText == L"スタート")
                {
                    m_startClicked = true;
                }
                else if (clickedText == L"設定")
                {
                    m_settingsClicked = true;
                }
                else if (clickedText == L"エディタ")
                {
                    m_editClicked = true;
                }
                else if (clickedText == L"終了")
                {
                    m_exitClicked = true;
                }
            }
        }
        return;
    }

    // 入力マネージャーからマウスの状態およびキーボードのトラッカーを取得
    auto mouse = InputManager::GetInstance().GetMouseState();
    auto& kb = InputManager::GetInstance().GetKeyboardTracker();

    // 上方向、下方向、決定キーの押下判定
    bool upPressed = (kb.IsKeyPressed(DirectX::Keyboard::Up) || kb.IsKeyPressed(DirectX::Keyboard::W));
    bool downPressed = (kb.IsKeyPressed(DirectX::Keyboard::Down) || kb.IsKeyPressed(DirectX::Keyboard::S));
    bool enterPressed = (kb.IsKeyPressed(DirectX::Keyboard::Enter) || kb.IsKeyPressed(DirectX::Keyboard::Space));

    // 上キーが押されたとき、選択インデックスを上に移動
    if (upPressed && !m_prevUp)
    {
        m_selectedIndex--;
        if (m_selectedIndex < 0)
            m_selectedIndex = static_cast<int>(m_buttons.size()) - 1;
    }
    // 下キーが押されたとき、選択インデックスを下に移動
    if (downPressed && !m_prevDown)
    {
        m_selectedIndex++;
        if (m_selectedIndex >= static_cast<int>(m_buttons.size()))
            m_selectedIndex = 0;
    }

    // 出力解像度の幅と高さを取得し、サイズ変化時のみボタン配置を再計算する
    auto size = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(size.right - size.left);
    float screenH = static_cast<float>(size.bottom - size.top);
    if (screenW != m_lastScreenW || screenH != m_lastScreenH)
    {
        UpdateButtonLayout(screenW, screenH);
    }

    int mouseX = mouse.x;
    int mouseY = mouse.y;

    // マウスカーソルが移動した際、ホバーしているボタンを自動的に選択状態にする
    if (mouseY != m_prevMouseY)
    {
        for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i)
        {
            if (m_buttons[i].Contains(mouseX, mouseY))
            {
                m_selectedIndex = i;
                break;
            }
        }
    }

    // すべてのボタンの選択状態とアニメーション進行度を更新
    for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i)
    {
        m_buttons[i].SetSelected(i == m_selectedIndex);
        m_buttons[i].Update(context);
    }

    // マウスの左ボタンが新しく押された瞬間を検出
    bool leftClick = mouse.leftButton && !m_prevLeftClick;

    // 決定キーまたは左クリックが入力された場合の処理
    if ((enterPressed && !m_prevEnter) || leftClick)
    {
        bool isClickValid = true;

        // マウスによるクリックの場合、本当に選択中のボタン上をクリックしたか検証する
        if (leftClick && !m_buttons[m_selectedIndex].Contains(mouseX, mouseY))
        {
            isClickValid = false;
        }

        if (isClickValid)
        {
            // 設定ボタンの場合は直接設定画面UIを開くフラグを立てる
            if (m_buttons[m_selectedIndex].GetText() == L"設定")
            {
                m_settingsClicked = true;
            }
            else
            {
                // その他のボタンの場合は画面遷移演出を開始する
                m_transitionState = TransitionState::ExpandHorizontal;
                m_transitionProgress = 0.0f;
                m_clickedIndex = m_selectedIndex;
                m_startRect = m_buttons[m_selectedIndex].GetRect();
            }
        }
    }

    // 次フレームの入力判定のために現在の入力状態を保存
    m_prevUp = upPressed;
    m_prevDown = downPressed;
    m_prevEnter = enterPressed;
    m_prevLeftClick = mouse.leftButton;
    m_prevMouseY = mouseY;
}

/**
 * @brief タイトル画面の毎フレームの描画処理
 *
 * @param context ゲーム全体の共有データを保持するゲームコンテキスト
 * @param textRenderer ボタン用テキストを描画するレンダラー
 * @param titleTextRenderer タイトルロゴを描画する大型テキストレンダラー
 */
void Title::Render(GameContext& context, TextRenderer* textRenderer, TextRenderer* titleTextRenderer)
{
    // 画面の出力解像度を取得
    auto outputSize = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(outputSize.right - outputSize.left);
    float screenH = static_cast<float>(outputSize.bottom - outputSize.top);

    // スプライトバッチによる2D描画を開始
    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, context.commonStates.NonPremultiplied());

    // 各ボタンのベース背景を描画
    for (auto& btn : m_buttons)
    {
        btn.RenderBase(m_spriteBatch.get(), m_blankTexture.Get());
    }

    // 背景に配置する斜め帯のパラメータを設定して描画
    DirectX::SimpleMath::Vector2 bandPos(screenW * BAND_X_RATIO, screenH * BAND_Y_RATIO);
    DirectX::SimpleMath::Vector2 bandOrigin(0.5f, 0.5f);
    DirectX::SimpleMath::Vector2 bandScale(BAND_WIDTH, screenH * BAND_HEIGHT_RATIO);
    DirectX::SimpleMath::Color bandColor(BAND_COLOR_R, BAND_COLOR_G, BAND_COLOR_B, BAND_COLOR_A);
    constexpr float rotation = DirectX::XMConvertToRadians(BAND_ANGLE_DEG);

    m_spriteBatch->Draw(m_blankTexture.Get(), bandPos, nullptr, bandColor, rotation, bandOrigin, bandScale);

    // 各ボタンの選択時ハイライトを描画
    for (auto& btn : m_buttons)
    {
        btn.RenderHighlight(m_spriteBatch.get(), m_blankTexture.Get());
    }

    // タイトルロゴの文字列を描画
    if (titleTextRenderer)
    {
        // 画面サイズからロゴ用の動的スケールを計算
        float uiScale = std::min(screenW / 1280.0f, screenH / 720.0f);
        float dynamicLogoScale = LOGO_SCALE * uiScale;

        // X, Y 座標も画面サイズに合わせて動的に配置
        DirectX::SimpleMath::Vector2 dynamicLogoPos(LOGO_POS_X * uiScale, LOGO_POS_Y * uiScale);

        titleTextRenderer->DrawString(
            m_spriteBatch.get(), L"GREEDY ESCAPE", dynamicLogoPos,
            DirectX::SimpleMath::Color(LOGO_COLOR_R, LOGO_COLOR_G, LOGO_COLOR_B, LOGO_COLOR_A), TextAlignment::Left,
            dynamicLogoScale);
    }

    // 各ボタンのテキストを描画
    for (auto& btn : m_buttons)
    {
        btn.RenderText(m_spriteBatch.get(), textRenderer);
    }

    // トランジションアニメーションが有効な場合の描画処理
    if (m_transitionState != TransitionState::None)
    {
        float p = std::min(m_transitionProgress, 1.0f);
        float easeP = 1.0f - std::pow(1.0f - p, EASE_POWER);

        float left = static_cast<float>(m_startRect.left);
        float right = static_cast<float>(m_startRect.right);
        float top = static_cast<float>(m_startRect.top);
        float bottom = static_cast<float>(m_startRect.bottom);

        // 選択されたボタンの矩形から左右へ水平に拡大
        if (m_transitionState == TransitionState::ExpandHorizontal)
        {
            left = left + (0.0f - left) * easeP;
            right = right + (screenW - right) * easeP;
        }
        // 上下方向にも拡大して画面全体を覆う
        else if (m_transitionState == TransitionState::ExpandVertical ||
                 m_transitionState == TransitionState::FadeToBlack)
        {
            left = 0.0f;
            right = screenW;

            if (m_transitionState == TransitionState::ExpandVertical)
            {
                top = top + (0.0f - top) * easeP;
                bottom = bottom + (screenH - bottom) * easeP;
            }
            else
            {
                top = 0.0f;
                bottom = screenH;
            }
        }

        DirectX::SimpleMath::Vector2 pos(left, top);
        DirectX::SimpleMath::Vector2 scale(right - left, bottom - top);
        DirectX::SimpleMath::Color cyanColor(TRANSITION_COLOR_R, TRANSITION_COLOR_G, TRANSITION_COLOR_B,
                                             TRANSITION_COLOR_A);
        m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, cyanColor, 0.0f, DirectX::SimpleMath::Vector2::Zero,
                            scale);

        // 黒へのフェードアウトを重ねて暗転させる
        if (m_transitionState == TransitionState::FadeToBlack)
        {
            DirectX::SimpleMath::Color blackColor(0.0f, 0.0f, 0.0f, p);
            m_spriteBatch->Draw(m_blankTexture.Get(), DirectX::SimpleMath::Vector2::Zero, nullptr, blackColor, 0.0f,
                                DirectX::SimpleMath::Vector2::Zero, DirectX::SimpleMath::Vector2(screenW, screenH));
        }
    }

    // スプライトバッチの描画を終了
    m_spriteBatch->End();
}