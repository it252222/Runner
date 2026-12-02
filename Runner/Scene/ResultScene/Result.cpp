#include "pch.h"
#include "Result.h"
#include <algorithm>
#include <cmath>

/**
 * @brief 数値にカンマ区切りのフォーマットを適用する
 * 
 * @param value フォーマット対象の整数値
 * 
 * @return カンマ区切りが適用されたワイド文字列
 */
static std::wstring FormatWithCommas(int value)
{
    // 整数を文字列に変換
    std::wstring s = std::to_wstring(value);

    // 文字列の後ろから数えて、カンマを挿入し始める初期位置を算出
    int insertPosition = static_cast<int>(s.length()) - 3;

    // 挿入位置が文字列の先頭より後ろである限りループしてカンマを入れる
    while (insertPosition > 0)
    {
        s.insert(insertPosition, L",");
        insertPosition -= 3;
    }
    return s;
}

/**
 * @brief リザルト画面の初期化処理
 * @param context ゲーム全体の状態やデバイスを保持するコンテキスト
 */
void Result::Initialize(GameContext& context)
{
    // DirectXのデバイスとデバイスコンテキストを取得
    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    // 2D描画用のスプライトバッチと、ステート管理オブジェクトを生成
    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context3D);
    m_states = std::make_unique<DirectX::CommonStates>(device);

    // 画面全体を覆う半透明背景を描画するため白テクスチャを生成
    CreateBlankTexture(device);

    // 文字列描画用のフォントレンダラーを初期化し、指定のフォントを読み込む
    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(device, L"Resources/font/Lubrifont_54.spritefont");
}

/**
 * @brief リザルト画面を表示し、持ち帰ったアイテム情報をセットする
 * @param items プレイヤーが持ち帰ったアイテムのスマートポインタの配列
 */
void Result::Show(const std::vector<std::shared_ptr<Item>>& items)
{
    // リザルト画面をアクティブにする
    m_isActive = true;

    // UIアニメーション用の各種変数をリセット
    m_displayValue = 0.0f; // 画面上の合計金額スコア
    m_blinkTimer = 0.0f;   // 案内テキストの点滅用タイマー
    m_modelTimer = 0.0f;   // 3Dモデルの浮遊演出用タイマー

    // 売却演出用の変数を初期化
    m_startDelayTimer = START_DELAY; // 画面表示後、売り始めるまでの待機時間をセット
    m_sellTimer = 0.0f;              // 次のアイテムを売却するまでの経過時間
    m_soldCount = 0;                 // まだ1つも売却していない状態にする
    m_isAllSold = false;             // すべて売り切った判定フラグを下ろす

    // 描画用リストをクリアし、引数で渡されたアイテム一覧を保持
    m_extractedItems.clear();
    m_rawItems = items; // 3Dモデル描画用にアイテムの実体をそのまま保持

    // 持ち帰ったアイテムの総額を計算する
    m_totalValue = 0;
    for (const auto& item : items)
    {
        m_totalValue += item->GetValue();
    }

    // テキスト描画用に、アイテム名と価値だけを抽出した専用リストを作成
    for (const auto& item : items)
    {
        ResultItem ri;
        ri.name = ToWString(item->GetName());
        ri.value = item->GetValue();
        m_extractedItems.push_back(ri);
    }
}

/**
 * @brief リザルト画面の更新処理
 * 
 * @param context ゲームコンテキスト
 */
void Result::Update(GameContext& context)
{
    // アクティブでない場合は処理をスキップ
    if (!m_isActive)
        return;

    // 前フレームからの経過時間（デルタタイム）を取得
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    // 演出用のタイマーを進める
    m_blinkTimer += dt * 3.0f; // 点滅は少し早めに進める
    m_modelTimer += dt;        // 3Dモデルの回転・浮遊速度

    // 画面表示直後の待機時間を処理する
    if (m_startDelayTimer > 0.0f)
    {
        m_startDelayTimer -= dt; // 待機タイマーを減らす
        return;                  // 待機中はアイテムの売却処理を行わず、ここで抜ける
    }

    // アイテムを1つずつ売却していく
    if (!m_isAllSold && !m_extractedItems.empty())
    {
        m_sellTimer += dt;

        // 設定された間隔が経過したら1つ売却する
        if (m_sellTimer >= SELL_INTERVAL)
        {
            m_sellTimer = 0.0f; // 次の売却に向けてタイマーをリセット

            // まだ売却していないアイテムが残っている場合
            if (m_soldCount < static_cast<int>(m_extractedItems.size()))
            {
                // 対象アイテムの価値分を、表示用の合計スコアに加算する
                m_displayValue += static_cast<float>(m_extractedItems[m_soldCount].value);

                // 売却完了としてカウントを進める
                m_soldCount++;

                // 今回の売却で全てのアイテムを売り切った場合の処理
                if (m_soldCount >= static_cast<int>(m_extractedItems.size()))
                {
                    m_isAllSold = true;
                    // 浮動小数の計算誤差をなくすため、最終スコアを正確な合計値に強制上書きする
                    m_displayValue = static_cast<float>(m_totalValue);
                }
            }
        }
    }
}

/**
 * @brief リザルト画面の描画処理
 * 
 * @param context ゲームコンテキスト
 */
void Result::Render(GameContext& context)
{
    if (!m_isActive)
        return;

    // 画面の出力サイズを取得
    auto outputSize = context.deviceResources.GetOutputSize();
    float screenW = static_cast<float>(outputSize.right - outputSize.left);
    float screenH = static_cast<float>(outputSize.bottom - outputSize.top);

    // 基準解像度に対するUIスケール比を計算
    float uiScale = std::min(screenW / 1280.0f, screenH / 720.0f);

    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // 2D UIの描画開始
    m_spriteBatch->Begin(DirectX::SpriteSortMode_Deferred, m_states->NonPremultiplied());

    // 画面全体を覆う半透明の黒背景を描画
    DirectX::SimpleMath::Vector2 bgPos(0, 0);
    DirectX::SimpleMath::Vector2 bgScale(screenW, screenH);
    DirectX::SimpleMath::Color bgColor(0.0f, 0.0f, 0.0f, BG_ALPHA);
    m_spriteBatch->Draw(m_blankTexture.Get(), bgPos, nullptr, bgColor, 0.0f, DirectX::SimpleMath::Vector2::Zero, bgScale);

    if (m_textRenderer)
    {
        // メインタイトルを左上に描画
        m_textRenderer->DrawString(m_spriteBatch.get(), L"MISSION CLEARED",
                                   DirectX::SimpleMath::Vector2(TITLE_POS_X * uiScale, TITLE_POS_Y * uiScale),
                                   DirectX::SimpleMath::Color(0.0f, 0.85f, 1.0f, 1.0f), TextAlignment::Left, 1.0f * uiScale);

        // レシート部分の見出しを描画
        float listStartY = LIST_START_Y * uiScale;
        m_textRenderer->DrawString(m_spriteBatch.get(), L"--- SOLD ITEMS ---",
                                   DirectX::SimpleMath::Vector2(TITLE_POS_X * uiScale, listStartY), DirectX::SimpleMath::Color(0.7f, 0.7f, 0.7f, 1.0f),
                                   TextAlignment::Left, 0.5f * uiScale);

        // レシートの最初の行のY座標を算出
        float currentY = listStartY + (LIST_ROW_SPACING * 1.5f * uiScale);

        // これまでに売却済みとなったアイテムだけをループする
        for (int i = 0; i < m_soldCount; ++i)
        {
            const auto& item = m_extractedItems[i];

            // アイテム名を左揃えで描画
            m_textRenderer->DrawString(m_spriteBatch.get(), item.name.c_str(), DirectX::SimpleMath::Vector2(TITLE_POS_X * uiScale, currentY),
                                       DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Left, 0.5f * uiScale);

            // アイテムの売却価格を右揃えで描画
            m_textRenderer->DrawFormatString(m_spriteBatch.get(), DirectX::SimpleMath::Vector2(600.0f * uiScale, currentY),
                                             DirectX::SimpleMath::Color(0.8f, 0.8f, 0.0f, 1.0f), TextAlignment::Right, 0.5f * uiScale,
                                             L"+ %d", item.value);

            // 次の行へY座標を下げる
            currentY += (ITEM_ROW_HEIGHT * 1.5f * uiScale);
        }

        // 合計スコアの見出しを右下に描画
        float scoreY = screenH - (SCORE_BOTTOM_OFFSET * uiScale);
        m_textRenderer->DrawString(
            m_spriteBatch.get(), L"TOTAL STASH VALUE",
            DirectX::SimpleMath::Vector2(screenW - (RIGHT_MARGIN * uiScale), scoreY - (SCORE_LABEL_OFFSET_Y * 1.5f * uiScale)),
            DirectX::SimpleMath::Color(0.7f, 0.7f, 0.7f, 1.0f), TextAlignment::Right, 0.5f * uiScale);

        // 表示用のスコアを整数にキャスト
        int currentScore = static_cast<int>(m_displayValue);

        // 実際の合計金額を大きく黄色で右下に描画
        m_textRenderer->DrawFormatString(m_spriteBatch.get(), DirectX::SimpleMath::Vector2(screenW - (RIGHT_MARGIN * uiScale), scoreY),
                                         DirectX::SimpleMath::Color(1.0f, 0.8f, 0.0f, 1.0f), TextAlignment::Right, 1.0f * uiScale, L"$ %d",
                                         currentScore);

        // すべての売却が完了した場合のみ、案内テキストを表示する
        if (m_isAllSold)
        {
            // Sin波を使ってアルファ値を変動させ、滑らかに点滅させる
            float alpha = (std::sin(m_blinkTimer) + 1.0f) * 0.5f * 0.8f + 0.2f;
            m_textRenderer->DrawString(m_spriteBatch.get(), L"Press SPACE to Title",
                                       DirectX::SimpleMath::Vector2(screenW * 0.5f, screenH - (50.0f * uiScale)),
                                       DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, alpha), TextAlignment::Center, 0.4f * uiScale);
        }
    }

    m_spriteBatch->End();

    // 3Dモデルの描画
    if (!m_rawItems.empty())
    {
        // 3D描画が正しく行われるよう、深度バッファをクリアしてリセットする
        Microsoft::WRL::ComPtr<ID3D11DepthStencilView> dsv;
        deviceContext->OMGetRenderTargets(0, nullptr, dsv.GetAddressOf());
        if (dsv)
            deviceContext->ClearDepthStencilView(dsv.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

        // 深度テストを有効にする
        deviceContext->OMSetDepthStencilState(context.commonStates.DepthDefault(), 0);

        // 3D空間の座標系を、2Dの画面座標系と一致させるための正射影マトリクス
        DirectX::SimpleMath::Matrix proj =
            DirectX::SimpleMath::Matrix::CreateOrthographicOffCenter(0.0f, screenW, screenH, 0.0f, -1000.0f, 1000.0f);

        // 3Dモデルの大きさを
        float modelScale = uiScale * 0.3f;
        DirectX::SimpleMath::Matrix view = DirectX::SimpleMath::Matrix::CreateScale(modelScale, modelScale, 1.0f);

        // モデル群を配置する基準点
        float modelBaseX = screenW * 0.75f;
        float modelBaseY = screenH * 0.4f;

        // 手元に残っているアイテムの数を計算
        int totalItems = static_cast<int>(m_rawItems.size());
        int remainingCount = totalItems - m_soldCount;

        if (remainingCount > 0)
        {
            int drawIndex = 0; // 円周上に配置するためのインデックス

            // まだ売却されていないアイテムだけをループして描画する
            for (int i = m_soldCount; i < totalItems; ++i, ++drawIndex)
            {
                // 残っている個数に応じて、等間隔になるよう配置角度を計算
                float angle = (drawIndex * DirectX::XM_2PI) / remainingCount;

                // アイテムが複数ある場合は円形に広げる
                float radius = (remainingCount > 1) ? 120.0f * uiScale : 0.0f;
                float posX = modelBaseX + std::cos(angle) * radius;

                // Y軸にはSin波を使って、ぷかぷかと浮遊しているようなアニメーションを加える
                float floatY = std::sin(m_modelTimer * 2.0f + drawIndex) * 20.0f * uiScale;
                float posY = modelBaseY + std::sin(angle) * radius * 0.3f + floatY;

                // アイテムをその場で自転させる
                float rotationY = m_modelTimer * 1.2f;

                // 画面外で見えないように描画命令を走らせる
                m_rawItems[i]->DrawIcon(deviceContext, context.commonStates, view, proj, DirectX::SimpleMath::Vector3(-10000.0f, -10000.0f, 0.0f));

                DirectX::SimpleMath::Vector3 localPos(posX / modelScale, posY / modelScale, 0.0f);

                // 算出した座標と自転角を元に、詳細表示用のモデルを描画する
                m_rawItems[i]->DrawInspect(deviceContext, context.commonStates, view, proj, localPos, rotationY);
            }
        }

        // 深度ステートを元に戻す
        deviceContext->OMSetDepthStencilState(context.commonStates.DepthNone(), 0);
    }
}

/**
 * @brief 描画用の白テクスチャを作成する
 * 
 * @param device Direct3Dデバイス
 */
void Result::CreateBlankTexture(ID3D11Device* device)
{
    // 初期化する色データ
    uint32_t pixel = WHITE_TEXTURE_COLOR;

    // テクスチャの設定構造体
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = WHITE_TEXTURE_DIM;
    desc.Height = WHITE_TEXTURE_DIM;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    // ピクセルデータを渡して初期化データ構造体を作成
    D3D11_SUBRESOURCE_DATA initData = {&pixel, sizeof(uint32_t), 0};

    // デバイスを使ってテクスチャ本体とシェーダーリソースを生成する
    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
    device->CreateTexture2D(&desc, &initData, tex.GetAddressOf());
    device->CreateShaderResourceView(tex.Get(), nullptr, m_blankTexture.ReleaseAndGetAddressOf());
}

/**
 * @brief stringをwstringに変換する
 * 
 * @param str 変換元のマルチバイト文字列
 * 
 * @return 変換されたワイド文字列
 */
std::wstring Result::ToWString(const std::string& str)
{
    // 空文字の場合はそのまま空のwstringを返す
    if (str.empty())
        return std::wstring();

    // 変換に必要なワイド文字のバッファサイズを計算する
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);

    // UTF-8からワイド文字列への変換処理を行う
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}