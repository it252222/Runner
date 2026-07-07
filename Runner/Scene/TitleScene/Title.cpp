#include "pch.h"
#include "Title.h"

using namespace DirectX;
using namespace DirectX::SimpleMath;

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

    int btnWidth = 300;
    int btnHeight = 60;
    int startY = screenH / 2;

    // ボタンの作成と配置
    Button btnStart, btnEdit, btnExit;

    RECT rectStart = {screenW / 2 - btnWidth / 2, startY, screenW / 2 + btnWidth / 2, startY + btnHeight};
    btnStart.Initialize(rectStart, L"Start Game");
    m_buttons.push_back(btnStart);

    startY += btnHeight + 20;
    RECT rectEdit = {screenW / 2 - btnWidth / 2, startY, screenW / 2 + btnWidth / 2, startY + btnHeight};
    btnEdit.Initialize(rectEdit, L"Stage Editor");
    m_buttons.push_back(btnEdit);

    startY += btnHeight + 20;
    RECT rectExit = {screenW / 2 - btnWidth / 2, startY, screenW / 2 + btnWidth / 2, startY + btnHeight};
    btnExit.Initialize(rectExit, L"Exit");
    m_buttons.push_back(btnExit);
}

void Title::Update(GameContext& context)
{
    for (auto& btn : m_buttons)
    {
        btn.Update(context);
    }
}

void Title::Render(GameContext& context, TextRenderer* textRenderer)
{
    auto outputSize = context.deviceResources.GetOutputSize();
    int screenW = outputSize.right - outputSize.left;

    m_spriteBatch->Begin(SpriteSortMode_Deferred, m_states->NonPremultiplied());

    if (textRenderer)
    {
        // タイトルロゴの描画 (DarkRed相当)
        textRenderer->DrawString(m_spriteBatch.get(), L"ESCAPE THE MAZE", Vector2(screenW / 2.0f, 150.0f),
                                 Color(0.55f, 0.0f, 0.0f, 1.0f), TextAlignment::Center);

        // 【テスト】%d 等を用いたフォーマット文字列の描画 (Gray相当)
        textRenderer->DrawFormatString(m_spriteBatch.get(), Vector2(screenW - 20.0f, outputSize.bottom - 30.0f),
                                       Color(0.5f, 0.5f, 0.5f, 1.0f), TextAlignment::Right, L"Version %d.%d", 1, 0);
    }

    // 各ボタンの描画
    for (auto& btn : m_buttons)
    {
        btn.Render(m_spriteBatch.get(), textRenderer, m_blankTexture.Get());
    }

    m_spriteBatch->End();
}

bool Title::IsStartClicked() const
{
    return m_buttons.size() > 0 && m_buttons[0].IsClicked();
}
bool Title::IsEditClicked() const
{
    return m_buttons.size() > 1 && m_buttons[1].IsClicked();
}
bool Title::IsExitClicked() const
{
    return m_buttons.size() > 2 && m_buttons[2].IsClicked();
}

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