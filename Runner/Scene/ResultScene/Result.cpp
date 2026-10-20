#include "pch.h"
#include "Result.h"
#include <algorithm>

using namespace DirectX;
using namespace DirectX::SimpleMath;

/**
 * @brief 数値にカンマ区切りのフォーマットを適用する
 * 
 * @param value 対象の数値
 * 
 * @return カンマ区切りされた文字列
 */
std::wstring FormatWithCommas(int value)
{
    std::wstring s = std::to_wstring(value);
    int insertPosition = static_cast<int>(s.length()) - 3;
    while (insertPosition > 0)
    {
        s.insert(insertPosition, L",");
        insertPosition -= 3;
    }
    return s;
}

/**
 * @brief 初期化処理
 * 
 * @param context ゲームコンテキスト
 */
void Result::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<SpriteBatch>(context3D);
    m_states = std::make_unique<CommonStates>(device);

    CreateBlankTexture(device);

    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(device, L"Resources/font/Lubrifont_18.spritefont");

    m_largeTextRenderer = std::make_unique<TextRenderer>();
    m_largeTextRenderer->Initialize(device, L"Resources/font/Lubrifont_54.spritefont");
}

/**
 * @brief リザルト画面を表示する
 * 
 * @param items 持ち帰ったアイテムのリスト
 */
void Result::Show(const std::vector<std::shared_ptr<Item>>& items)
{
    m_isActive = true;
    m_displayValue = 0.0f; // 0からカウントアップ開始
    m_extractedItems.clear();

    // 渡されたアイテムのリストから、合計金額を計算する
    m_totalValue = 0;
    for (const auto& item : items)
    {
        m_totalValue += item->GetValue();
    }

    // 持ち帰ったアイテムをリザルト表示用のリストにする
    for (const auto& item : items)
    {
        ResultItem ri;
        ri.name = ToWString(item->GetName());
        ri.value = item->GetValue();
        m_extractedItems.push_back(ri);
    }
}

/**
 * @brief 更新処理
 * 
 * @param context ゲームコンテキスト
 */
void Result::Update(GameContext& context)
{
    if (!m_isActive)
        return;

    // スピード感のあるカウントアップ演出
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());
    float diff = m_totalValue - m_displayValue;

    if (diff > COUNTUP_THRESHOLD)
    {
        m_displayValue += diff * COUNTUP_SPEED_FACTOR * dt; // カウントアップ速度調整
    }
    else
    {
        m_displayValue = static_cast<float>(m_totalValue);
    }
}

/**
 * @brief 描画処理
 * 
 * @param context ゲームコンテキスト
 */
void Result::Render(GameContext& context)
{
    if (!m_isActive)
        return;

    auto outputSize = context.deviceResources.GetOutputSize();
    int screenW = outputSize.right - outputSize.left;
    int screenH = outputSize.bottom - outputSize.top;

    m_spriteBatch->Begin(SpriteSortMode_Deferred, m_states->NonPremultiplied());

    // 背景を半透明の黒で覆う
    Vector2 bgPos(0, 0);
    Vector2 bgScale(static_cast<float>(screenW), static_cast<float>(screenH));
    Color bgColor(0.0f, 0.0f, 0.0f, BG_ALPHA);
    m_spriteBatch->Draw(m_blankTexture.Get(), bgPos, nullptr, bgColor, 0.0f, Vector2::Zero, bgScale);

    // 大きなテキスト
    if (m_largeTextRenderer)
    {
        m_largeTextRenderer->DrawString(m_spriteBatch.get(), L"MISSION CLEARED", Vector2(TITLE_POS_X, TITLE_POS_Y),
                                        Color(0.0f, 0.85f, 1.0f, 1.0f), TextAlignment::Left, 1.0f);
    }

    // 持ち帰ったアイテムの一覧表示
    if (m_textRenderer)
    {
        float listStartY = LIST_START_Y;
        m_textRenderer->DrawString(m_spriteBatch.get(), L"--- EXTRACTED LOOT ---", Vector2(TITLE_POS_X, listStartY),
                                   Color(0.7f, 0.7f, 0.7f, 1.0f), TextAlignment::Left);

        float currentY = listStartY + LIST_ROW_SPACING;
        for (const auto& item : m_extractedItems)
        {
            // アイテム名
            m_textRenderer->DrawString(m_spriteBatch.get(), item.name.c_str(), Vector2(TITLE_POS_X, currentY),
                                       Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Left);

            // 価値・金額
            m_textRenderer->DrawFormatString(m_spriteBatch.get(), Vector2(400.0f, currentY),
                                             Color(0.8f, 0.8f, 0.0f, 1.0f), TextAlignment::Right, 1.0f, L"+ %d",
                                             item.value);
            currentY += ITEM_ROW_HEIGHT;
        }

        // 合計スコアの描画
        float scoreY = screenH - SCORE_BOTTOM_OFFSET;
        m_textRenderer->DrawString(m_spriteBatch.get(), L"TOTAL STASH VALUE",
                                   Vector2(screenW - RIGHT_MARGIN, scoreY - SCORE_LABEL_OFFSET_Y),
                                   Color(0.7f, 0.7f, 0.7f, 1.0f), TextAlignment::Right);

        int currentScore = static_cast<int>(m_displayValue);
        if (m_largeTextRenderer)
        {
            std::wstring scoreStr = L"$ " + FormatWithCommas(currentScore);

            m_largeTextRenderer->DrawFormatString(m_spriteBatch.get(), Vector2(screenW - RIGHT_MARGIN, scoreY),
                                                  Color(1.0f, 0.8f, 0.0f, 1.0f), TextAlignment::Right, 1.0f, L"$ %d",
                                                  currentScore);
        }
    }

    m_spriteBatch->End();
}

/**
 * @brief 描画用の白テクスチャを作成する
 * 
 * @param device Direct3Dデバイス
 */
void Result::CreateBlankTexture(ID3D11Device* device)
{
    uint32_t pixel = WHITE_TEXTURE_COLOR;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = WHITE_TEXTURE_DIM;
    desc.Height = WHITE_TEXTURE_DIM;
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

/**
 * @brief stringをwstringに変換する
 * 
 * @param str 変換元のstring
 * @return 変換後のwstring
 */
std::wstring Result::ToWString(const std::string& str)
{
    if (str.empty())
        return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}