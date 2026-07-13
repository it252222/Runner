#include "pch.h"
#include "Result.h"
#include <algorithm>

using namespace DirectX;
using namespace DirectX::SimpleMath;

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

void Result::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto context3D = context.deviceResources.GetD3DDeviceContext();

    m_spriteBatch = std::make_unique<SpriteBatch>(context3D);
    m_states = std::make_unique<CommonStates>(device);

    CreateBlankTexture(device);

    // ★ Resultクラス内で直接フォントを読み込んで準備する
    m_textRenderer = std::make_unique<TextRenderer>();
    m_textRenderer->Initialize(device, L"Resources/font/Lubrifont_18.spritefont");

    m_largeTextRenderer = std::make_unique<TextRenderer>();
    m_largeTextRenderer->Initialize(device, L"Resources/font/Lubrifont_54.spritefont");
}

// Result.cpp の Show関数だけを以下に書き換えてください（他はそのまま）

void Result::Show(const std::vector<std::shared_ptr<Item>>& items)
{
    m_isActive = true;
    m_displayValue = 0.0f; // 0からカウントアップ開始
    m_extractedItems.clear();

    // ★ 渡されたアイテムのリストから、合計金額を計算する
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

void Result::Update(GameContext& context)
{
    if (!m_isActive)
        return;

    // スピード感のあるカウントアップ演出
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());
    float diff = m_totalValue - m_displayValue;

    if (diff > 0.5f)
    {
        m_displayValue += diff * 5.0f * dt; // 5.0fを大きくするとカウントが早くなります
    }
    else
    {
        m_displayValue = static_cast<float>(m_totalValue);
    }
}

void Result::Render(GameContext& context)
{
    if (!m_isActive)
        return;

    auto outputSize = context.deviceResources.GetOutputSize();
    int screenW = outputSize.right - outputSize.left;
    int screenH = outputSize.bottom - outputSize.top;

    m_spriteBatch->Begin(SpriteSortMode_Deferred, m_states->NonPremultiplied());

    // 1. 背景を半透明の黒で覆う
    Vector2 bgPos(0, 0);
    Vector2 bgScale(static_cast<float>(screenW), static_cast<float>(screenH));
    Color bgColor(0.0f, 0.0f, 0.0f, 0.85f); // 85%の不透明度
    m_spriteBatch->Draw(m_blankTexture.Get(), bgPos, nullptr, bgColor, 0.0f, Vector2::Zero, bgScale);

    // 2. 「MISSION CLEARED」などの大きなテキスト
    if (m_largeTextRenderer)
    {
        m_largeTextRenderer->DrawString(m_spriteBatch.get(), L"MISSION CLEARED", Vector2(50.0f, 50.0f),
                                        Color(0.0f, 0.85f, 1.0f, 1.0f), TextAlignment::Left, 1.0f);
    }

    // 3. 持ち帰ったアイテムの一覧表示
    if (m_textRenderer)
    {
        float listStartY = 150.0f;
        m_textRenderer->DrawString(m_spriteBatch.get(), L"--- EXTRACTED LOOT ---", Vector2(50.0f, listStartY),
                                   Color(0.7f, 0.7f, 0.7f, 1.0f), TextAlignment::Left);

        float currentY = listStartY + 40.0f;
        for (const auto& item : m_extractedItems)
        {
            // アイテム名（左寄せ）
            m_textRenderer->DrawString(m_spriteBatch.get(), item.name.c_str(), Vector2(50.0f, currentY),
                                       Color(1.0f, 1.0f, 1.0f, 1.0f), TextAlignment::Left);

            // 価値・金額（少し右にずらして表示）
            m_textRenderer->DrawFormatString(m_spriteBatch.get(), Vector2(400.0f, currentY),
                                             Color(0.8f, 0.8f, 0.0f, 1.0f), TextAlignment::Right, 1.0f, L"+ %d",
                                             item.value);
            currentY += 35.0f;
        }

        // 4. 合計スコアの描画
        float scoreY = screenH - 100.0f;
        m_textRenderer->DrawString(m_spriteBatch.get(), L"TOTAL STASH VALUE", Vector2(screenW - 50.0f, scoreY - 30.0f),
                                   Color(0.7f, 0.7f, 0.7f, 1.0f), TextAlignment::Right);

        int currentScore = static_cast<int>(m_displayValue);
        if (m_largeTextRenderer)
        {
            std::wstring scoreStr = L"$ " + FormatWithCommas(currentScore);

            m_largeTextRenderer->DrawFormatString(m_spriteBatch.get(), Vector2(screenW - 50.0f, scoreY),
                                                  Color(1.0f, 0.8f, 0.0f, 1.0f), TextAlignment::Right, 1.0f, L"$ %d",
                                                  currentScore);
        }
    }

    m_spriteBatch->End();
}

void Result::CreateBlankTexture(ID3D11Device* device)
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

std::wstring Result::ToWString(const std::string& str)
{
    if (str.empty())
        return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}