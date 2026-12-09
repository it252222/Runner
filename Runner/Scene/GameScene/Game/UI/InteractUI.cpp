#include "pch.h"
#include "InteractUI.h"
#include "../GameEngine/Engine/System/ResourceManager.h"
#include <Effects.h>
#include <d3dcompiler.h>
#include <DirectXColors.h>
#include <cmath>
#pragma comment(lib, "d3dcompiler.lib")

namespace
{
    // ファイルパス定数
    const wchar_t* ARROW_MODEL_PATH = L"Resources/Models/Arrow.cmo";
    const wchar_t* VS_PATH = L"Resources/Shaders/ObjectVS.cso";
    const wchar_t* PS_PATH = L"Resources/Shaders/ObjectPS.cso";

    // アニメーション・描画定数
    constexpr float HOVER_ROTATION_SPEED = 0.05f; // 毎フレームの回転角度加算値
    constexpr float HOVER_AMPLITUDE = 0.1f;       // 上下移動の振れ幅
    constexpr float HOVER_Y_OFFSET = 0.6f;        // 対象の基準座標から上に浮かせるオフセット
    constexpr float MODEL_SCALE = 0.1f;           // 矢印モデルの描画スケール

    // マテリアル定数
    constexpr float DEFAULT_METALLIC = 0.0f;
    constexpr float DEFAULT_SMOOTHNESS = 0.5f;
    constexpr float DEFAULT_LIGHT_INTENSITY = 3.0f;
}

/**
 * @brief インタラクトUIを初期化し、矢印モデルや単色テクスチャを生成します。
 *
 * @param context ゲームコンテキスト
 */
void InteractUI::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    // 矢印モデルの読み込み
    m_model = ResourceManager::GetInstance().GetModelCMO(device, ARROW_MODEL_PATH, fx);

    // 単色の赤色テクスチャを作成して矢印に適用する
    DirectX::SimpleMath::Color pixelColor(DirectX::Colors::Red);
    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = 1;
    texDesc.Height = 1;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = &pixelColor;
    initData.SysMemPitch = sizeof(DirectX::SimpleMath::Color);

    Microsoft::WRL::ComPtr<ID3D11Texture2D> colorTex;
    if (SUCCEEDED(device->CreateTexture2D(&texDesc, &initData, colorTex.GetAddressOf())))
    {
        device->CreateShaderResourceView(colorTex.Get(), nullptr, m_texture.ReleaseAndGetAddressOf());
    }

    // 頂点シェーダーとピクセルシェーダーの読み込み
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    HRESULT hrVS = D3DReadFileToBlob(VS_PATH, vsBlob.GetAddressOf());
    if (SUCCEEDED(hrVS))
    {
        device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                                   m_vertexShader.ReleaseAndGetAddressOf());
    }

    HRESULT hrPS = D3DReadFileToBlob(PS_PATH, psBlob.GetAddressOf());
    if (SUCCEEDED(hrPS))
    {
        device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                                  m_pixelShader.ReleaseAndGetAddressOf());
    }

    // 頂点レイアウトの生成
    if (SUCCEEDED(hrVS) && m_model)
    {
        const D3D11_INPUT_ELEMENT_DESC manualLayout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
             0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
             0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0}};
        device->CreateInputLayout(manualLayout, 5, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                                  m_inputLayout.ReleaseAndGetAddressOf());
    }

    // 定数バッファの生成
    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    desc.ByteWidth = sizeof(TransformBufferData);
    device->CreateBuffer(&desc, nullptr, m_transformBuffer.ReleaseAndGetAddressOf());

    desc.ByteWidth = sizeof(LightBufferData);
    device->CreateBuffer(&desc, nullptr, m_lightBuffer.ReleaseAndGetAddressOf());

    // マテリアル定数バッファは不変値のためIMMUTABLEとして初期化時に格納
    MaterialBuffer initialMat = {DEFAULT_METALLIC, DEFAULT_SMOOTHNESS, DEFAULT_LIGHT_INTENSITY, 0.0f};
    D3D11_BUFFER_DESC matDesc = {};
    matDesc.Usage = D3D11_USAGE_IMMUTABLE;
    matDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    matDesc.ByteWidth = sizeof(MaterialBuffer);
    D3D11_SUBRESOURCE_DATA matInit = {&initialMat, 0, 0};
    device->CreateBuffer(&matDesc, &matInit, m_materialBuffer.ReleaseAndGetAddressOf());
}

/**
 * @brief インタラクトUIを対象の上に浮かせて描画します。
 *
 * @param context ゲームコンテキスト
 * @param position インタラクト対象のワールド座標
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 */
void InteractUI::Render(GameContext& context, const DirectX::XMFLOAT3& position, DirectX::CXMMATRIX view,
                        DirectX::CXMMATRIX proj)
{
    if (!m_model || !m_transformBuffer || !m_lightBuffer || !m_materialBuffer)
        return;

    // アニメーションの計算
    m_angle = std::fmod(m_angle + HOVER_ROTATION_SPEED, DirectX::XM_2PI);
    float hover = std::sin(m_angle) * HOVER_AMPLITUDE;

    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // スケール・回転・平行移動を合成したワールド行列の作成
    DirectX::SimpleMath::Matrix world =
        DirectX::SimpleMath::Matrix::CreateScale(MODEL_SCALE) * DirectX::SimpleMath::Matrix::CreateRotationY(m_angle) *
        DirectX::SimpleMath::Matrix::CreateTranslation(position.x, position.y + HOVER_Y_OFFSET + hover, position.z);

    // 各種定数バッファの更新
    TransformBufferData tb;
    tb.world = DirectX::XMMatrixTranspose(world);
    tb.view = DirectX::XMMatrixTranspose(view);
    tb.projection = DirectX::XMMatrixTranspose(proj);
    deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

    deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &context.currentLightData, 0, 0);

    // 描画実行
    m_model->Draw(deviceContext, context.commonStates, world, view, proj, false,
                  [&]()
                  {
                      deviceContext->RSSetState(context.commonStates.CullClockwise());

                      if (m_texture)
                      {
                          deviceContext->PSSetShaderResources(0, 1, m_texture.GetAddressOf());
                          auto sampler = context.commonStates.LinearWrap();
                          deviceContext->PSSetSamplers(0, 1, &sampler);
                      }
                      if (m_vertexShader)
                          deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
                      if (m_pixelShader)
                          deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);
                      if (m_inputLayout)
                          deviceContext->IASetInputLayout(m_inputLayout.Get());

                      ID3D11Buffer* buffers[] = {m_transformBuffer.Get(), m_lightBuffer.Get(), m_materialBuffer.Get()};
                      deviceContext->VSSetConstantBuffers(0, 3, buffers);
                      deviceContext->PSSetConstantBuffers(0, 3, buffers);
                  });
}