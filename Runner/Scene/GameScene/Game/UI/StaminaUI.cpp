#include "pch.h"
#include "StaminaUI.h"
#include <d3dcompiler.h>
#pragma comment(lib, "d3dcompiler.lib")

namespace
{
    // ゲージの描画位置
    constexpr float UI_LEFT = -0.90f;
    constexpr float UI_RIGHT = -0.30f;
    constexpr float UI_TOP = -0.75f;
    constexpr float UI_BOTTOM = -0.80f;

    // シェーダーファイルパス
    const wchar_t* VS_PATH = L"Resources/Shaders/StaminaVS.cso";
    const wchar_t* PS_PATH = L"Resources/Shaders/StaminaPS.cso";
}

StaminaUI::StaminaUI() : m_currentRatio(1.0f), m_isExhausted(false)
{
}

/**
 * @brief スタミナゲージを描画するための頂点バッファと独自シェーダーを生成します。
 *
 * @param device リソース生成用のDirect3Dデバイス
 * @param context デバイスコンテキスト
 */
void StaminaUI::Initialize(ID3D11Device* device, ID3D11DeviceContext* /*context*/)
{
    m_hasCachedCB = false;

    // 画面左下に配置する長方形ポリゴンの頂点座標
    UIVertex vertices[] = {
        {DirectX::SimpleMath::Vector3(UI_LEFT, UI_TOP, 0.0f), DirectX::SimpleMath::Vector2(0.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(UI_RIGHT, UI_TOP, 0.0f), DirectX::SimpleMath::Vector2(1.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(UI_LEFT, UI_BOTTOM, 0.0f), DirectX::SimpleMath::Vector2(0.0f, 1.0f)},

        {DirectX::SimpleMath::Vector3(UI_LEFT, UI_BOTTOM, 0.0f), DirectX::SimpleMath::Vector2(0.0f, 1.0f)},
        {DirectX::SimpleMath::Vector3(UI_RIGHT, UI_TOP, 0.0f), DirectX::SimpleMath::Vector2(1.0f, 0.0f)},
        {DirectX::SimpleMath::Vector3(UI_RIGHT, UI_BOTTOM, 0.0f), DirectX::SimpleMath::Vector2(1.0f, 1.0f)},
    };

    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = sizeof(vertices);
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit = {vertices};
    device->CreateBuffer(&vbd, &vinit, m_vertexBuffer.ReleaseAndGetAddressOf());

    // スタミナの残量と枯渇フラグをシェーダーに渡すための定数バッファを作成する
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    cbd.ByteWidth = sizeof(StaminaConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_constantBuffer.ReleaseAndGetAddressOf());

    // ゲージの色と枠線を計算するカスタムシェーダーを読み込む
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    HRESULT hr = D3DReadFileToBlob(VS_PATH, vsBlob.GetAddressOf());
    if (SUCCEEDED(hr))
    {
        device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                                   m_vertexShader.ReleaseAndGetAddressOf());
    }

    hr = D3DReadFileToBlob(PS_PATH, psBlob.GetAddressOf());
    if (SUCCEEDED(hr))
    {
        device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                                  m_pixelShader.ReleaseAndGetAddressOf());
    }

    // 頂点レイアウト
    if (vsBlob)
    {
        D3D11_INPUT_ELEMENT_DESC layout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        };
        device->CreateInputLayout(layout, ARRAYSIZE(layout), vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                                  m_inputLayout.ReleaseAndGetAddressOf());
    }
}

/**
 * @brief プレイヤーから受け取った最新のスタミナ残量と状態を保存します。
 *
 * @param ratio スタミナの割合
 * @param isExhausted 枯渇ペナルティ中かどうかのフラグ
 */
void StaminaUI::Update(float ratio, bool isExhausted)
{
    m_currentRatio = ratio;
    m_isExhausted = isExhausted;
}

/**
 * @brief スタミナゲージのポリゴンを画面に描画します。
 *
 * @param context ゲーム全体の共有データ
 */
void StaminaUI::Render(GameContext& context)
{
    if (!m_vertexBuffer || !m_vertexShader || !m_pixelShader || !m_inputLayout || !m_constantBuffer)
        return;

    auto d3dContext = context.deviceResources.GetD3DDeviceContext();

    // スタミナ情報が変化したフレームのみ定数バッファ経由で転送する
    if (!m_hasCachedCB || m_cachedRatio != m_currentRatio || m_cachedExhausted != m_isExhausted)
    {
        D3D11_MAPPED_SUBRESOURCE mappedResource;
        if (SUCCEEDED(d3dContext->Map(m_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource)))
        {
            auto cb = reinterpret_cast<StaminaConstantBuffer*>(mappedResource.pData);
            cb->ratio = m_currentRatio;
            cb->isExhausted = m_isExhausted ? 1 : 0;
            cb->padding = DirectX::SimpleMath::Vector2(0.0f, 0.0f);
            d3dContext->Unmap(m_constantBuffer.Get(), 0);

            m_cachedRatio = m_currentRatio;
            m_cachedExhausted = m_isExhausted;
            m_hasCachedCB = true;
        }
    }

    UINT stride = sizeof(UIVertex);
    UINT offset = 0;
    d3dContext->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    d3dContext->IASetInputLayout(m_inputLayout.Get());
    d3dContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // UIは3D空間よりも手前に強制描画するため、深度テストを無効化する
    d3dContext->OMSetDepthStencilState(context.commonStates.DepthNone(), 0);
    d3dContext->OMSetBlendState(context.commonStates.AlphaBlend(), nullptr, 0xFFFFFFFF);
    d3dContext->RSSetState(context.commonStates.CullNone());

    d3dContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    d3dContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    d3dContext->PSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());

    d3dContext->Draw(6, 0);

    // 描画後、3D空間用の通常ステートに戻す
    d3dContext->OMSetDepthStencilState(context.commonStates.DepthDefault(), 0);
    d3dContext->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
    d3dContext->RSSetState(context.commonStates.CullCounterClockwise());
}