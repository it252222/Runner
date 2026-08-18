#include "pch.h"
#include "Title.h"
#include <Keyboard.h>
#include <Mouse.h>
#include <cmath>
#include <algorithm>

using namespace DirectX;
using namespace DirectX::SimpleMath;

/**
 * @brief タイトル画面の初期化、ボタンの配置計算などを行います。
 * @param context ゲーム全体の共有データ
 * @param textRenderer テキスト描画クラスへのポインタ
 */
void Title::Initialize(GameContext& context, TextRenderer* textRenderer)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<SpriteBatch>(context3D);
    m_states = std::make_unique<CommonStates>(device);

    CreateBlankTexture(device);

    auto outputSize = context.deviceResources.GetOutputSize();
    int screenW = outputSize.right - outputSize.left;
    int screenH = outputSize.bottom - outputSize.top;

    // 配置の開始位置
    int startY = screenH / 2;

    // 斜めの帯の角度から傾き率を計算
    float rotRad = XMConvertToRadians(BAND_ANGLE_DEG);
    float tanRot = tan(rotRad);

    const wchar_t* btnNames[] = {L"スタート", L"EDITOR", L"EXIT"};

    // つのボタンを生成
    for (int i = 0; i < sizeof(btnNames) / sizeof(btnNames[0]); ++i)
    {
        // ボタンの中心Y座標と、画面中央Y座標との差分を計算
        float btnCenterY = startY + BUTTON_HEIGHT / 2.0f;
        float dy = btnCenterY - (screenH * 0.5f);

        // 帯の中心線のX座標を、Yの差分と傾きを用いて逆算する
        float bandX = (screenW * 0.75f) - (dy * tanRot);

        // ボタンの右端を帯の中心に合わせ、そこから固定幅を引いて左端を求める
        int rightEdge = static_cast<int>(bandX);
        int startX = rightEdge - BUTTON_WIDTH;

        RECT rect = {startX, startY, rightEdge, startY + BUTTON_HEIGHT};

        Button btn;
        btn.Initialize(rect, btnNames[i]);
        m_buttons.push_back(btn);

        // 次のボタンのY座標へ
        startY += BUTTON_HEIGHT + BUTTON_MARGIN_Y;
    }

    // 初期状態は一番上の「START」を選択状態にする
    m_selectedIndex = 0;
}

/**
 * @brief キーボード・マウス入力を受け取り、UIの選択状態を更新します。
 * @param context ゲーム全体の共有データ
 */
void Title::Update(GameContext& context)
{
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    // ==========================================
    // トランジション演出中の専用処理
    // ==========================================
    if (m_transitionState != TransitionState::None)
    {
        // フェードアウトは少しゆっくり、拡大は速くする
        float speed = (m_transitionState == TransitionState::FadeToBlack) ? 2.0f : 4.0f;
        m_transitionProgress += dt * speed;

        if (m_transitionProgress >= 1.0f)
        {
            m_transitionProgress = 0.0f;

            // 状態を次のフェーズへ進める
            if (m_transitionState == TransitionState::ExpandHorizontal)
                m_transitionState = TransitionState::ExpandVertical;
            else if (m_transitionState == TransitionState::ExpandVertical)
                m_transitionState = TransitionState::FadeToBlack;
            else if (m_transitionState == TransitionState::FadeToBlack)
            {
                // 完全に真っ黒になった瞬間に、実際のシーン切り替えフラグを立てる
                if (m_clickedIndex == 0)
                    m_startClicked = true;
                if (m_clickedIndex == 1)
                    m_editClicked = true;
                if (m_clickedIndex == 2)
                    m_exitClicked = true;
            }
        }
        return; // トランジション中は以降のキーボードやマウスの操作を受け付けない
    }

    auto mouse = Mouse::Get().GetState();

    // キーボードによる上下選択処理
    bool upPressed = (context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::Up) ||
                      context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::W));
    bool downPressed = (context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::Down) ||
                        context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::S));
    bool enterPressed = (context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::Enter) ||
                         context.keyboardTracker.IsKeyPressed(DirectX::Keyboard::Space));

    if (upPressed && !m_prevUp)
    {
        m_selectedIndex--;
        if (m_selectedIndex < 0)
            m_selectedIndex = static_cast<int>(m_buttons.size()) - 1; // 上端を超えたら下端へループ
    }
    if (downPressed && !m_prevDown)
    {
        m_selectedIndex++;
        if (m_selectedIndex >= static_cast<int>(m_buttons.size()))
            m_selectedIndex = 0; // 下端を超えたら上端へループ
    }

    // ウィンドウサイズと内部描画解像度のズレを補正する
    HWND hwnd = context.deviceResources.GetWindow();
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);
    float clientW = static_cast<float>(clientRect.right - clientRect.left);
    float clientH = static_cast<float>(clientRect.bottom - clientRect.top);

    auto size = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(size.right - size.left);
    float screenH = static_cast<float>(size.bottom - size.top);

    // スケール比率を計算して、マウス座標を内部解像度に合わせる
    int mouseX = static_cast<int>(mouse.x * (screenW / clientW));
    int mouseY = static_cast<int>(mouse.y * (screenH / clientH));

    // マウスによるホバー選択 (スケーリングされたマウス座標を使用)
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

    // 確定した選択状態を各ボタンに通知し、アニメーションを進行させる
    for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i)
    {
        m_buttons[i].SetSelected(i == m_selectedIndex);
        m_buttons[i].Update(context);
    }

    // 決定処理
    bool leftClick = mouse.leftButton && !m_prevLeftClick;

    if ((enterPressed && !m_prevEnter) || leftClick)
    {
        bool isClickValid = true;

        // 左クリックの場合は、カーソルが本当にボタン上にあるか再確認
        if (leftClick && !m_buttons[m_selectedIndex].Contains(mouseX, mouseY))
        {
            isClickValid = false;
        }

        // 有効な決定操作であれば、トランジションを開始する
        if (isClickValid)
        {
            m_transitionState = TransitionState::ExpandHorizontal;
            m_transitionProgress = 0.0f;
            m_clickedIndex = m_selectedIndex;
            m_startRect = m_buttons[m_selectedIndex].GetRect();
        }
    }

    // トリガー判定用に現在の状態を保存
    m_prevUp = upPressed;
    m_prevDown = downPressed;
    m_prevEnter = enterPressed;
    m_prevLeftClick = mouse.leftButton;
    m_prevMouseY = mouseY;
}

/**
 * @brief 背景、斜め帯、ボタンを適切なレイヤー順で描画します。
 * @param context ゲーム全体の共有データ
 * @param textRenderer テキスト描画クラスへのポインタ
 * @param titleTextRenderer タイトルテキスト描画クラスへのポインタ
 */
void Title::Render(GameContext& context, TextRenderer* textRenderer, TextRenderer* titleTextRenderer)
{
    auto outputSize = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(outputSize.right - outputSize.left);
    float screenH = static_cast<float>(outputSize.bottom - outputSize.top);

    m_spriteBatch->Begin(SpriteSortMode_Deferred, m_states->NonPremultiplied());

    // ボタンのベース背景を描画
    for (auto& btn : m_buttons)
    {
        btn.RenderBase(m_spriteBatch.get(), m_blankTexture.Get());
    }

    // 斜めの帯を描画
    // グレーのボタンの上に被せることで、ボタンの右端が斜めに切り取られたように見える
    Vector2 bandPos(screenW * 0.75f, screenH * 0.5f);
    Vector2 bandOrigin(0.5f, 0.5f);
    Vector2 bandScale(BAND_WIDTH, screenH * 2.0f); // 画面端が切れないよう高さを2倍にする
    Color bandColor(0.0f, 0.85f, 1.0f, 1.0f);
    float rotation = XMConvertToRadians(BAND_ANGLE_DEG);

    m_spriteBatch->Draw(m_blankTexture.Get(), bandPos, nullptr, bandColor, rotation, bandOrigin, bandScale);

    // ボタンのハイライトを描画
    for (auto& btn : m_buttons)
    {
        btn.RenderHighlight(m_spriteBatch.get(), m_blankTexture.Get());
    }

    // テキストを描画
    if (textRenderer)
    {
        // メインロゴの描画
        titleTextRenderer->DrawString(m_spriteBatch.get(), L"GREEDY ESCAPE", Vector2(100.0f, 150.0f),
                                      Color(0.80f, 0.0f, 0.0f, 1.0f), TextAlignment::Left, 1.0f);
    }

    // ボタンのテキストを描画
    for (auto& btn : m_buttons)
    {
        btn.RenderText(m_spriteBatch.get(), textRenderer);
    }

    if (m_transitionState != TransitionState::None)
    {
        float p = std::min(m_transitionProgress, 1.0f);
        // イージング関数（動きの後半を滑らかに減速させる）
        float easeP = 1.0f - std::pow(1.0f - p, 3.0f);

        float left = static_cast<float>(m_startRect.left);
        float right = static_cast<float>(m_startRect.right);
        float top = static_cast<float>(m_startRect.top);
        float bottom = static_cast<float>(m_startRect.bottom);

        // 状態ごとの座標計算
        if (m_transitionState == TransitionState::ExpandHorizontal)
        {
            left = left + (0.0f - left) * easeP;
            right = right + (screenW - right) * easeP;
        }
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

        // 水色（選択時の色）の矩形を描画して画面を塗りつぶす
        Vector2 pos(left, top);
        Vector2 scale(right - left, bottom - top);
        Color cyanColor(0.0f, 0.85f, 1.0f, 1.0f);
        m_spriteBatch->Draw(m_blankTexture.Get(), pos, nullptr, cyanColor, 0.0f, Vector2::Zero, scale);

        // フェードアウト処理（真っ黒な矩形の透明度を上げていく）
        if (m_transitionState == TransitionState::FadeToBlack)
        {
            Color blackColor(0.0f, 0.0f, 0.0f, p);
            m_spriteBatch->Draw(m_blankTexture.Get(), Vector2::Zero, nullptr, blackColor, 0.0f, Vector2::Zero,
                                Vector2(screenW, screenH));
        }
    }

    m_spriteBatch->End();
}

/**
 * @brief 単色描画用の1x1ピクセルの白テクスチャを生成する
 * @param device Direct3Dデバイス
 */
void Title::CreateBlankTexture(ID3D11Device* device)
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