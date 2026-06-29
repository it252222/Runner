#include "pch.h"
#include "InteractUI.h"
#include <Effects.h>
#include <d3dcompiler.h>
#include <DirectXColors.h> // ★ 追加：色を使うため

#pragma comment(lib, "d3dcompiler.lib")

void InteractUI::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();

    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");
    m_model = DirectX::Model::CreateFromCMO(device, L"Resources/Models/Arrow.cmo", fx);

    // ==========================================
    // ★ Colors::Red を使った直感的な赤色テクスチャ作成
    // ==========================================
    DirectX::SimpleMath::Color pixelColor(DirectX::Colors::Red);

    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = 1;
    texDesc.Height = 1;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R32G32B32A32_FLOAT; // ★ ミニマップで使ったFloat4形式！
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

    // --- シェーダー読み込み ---
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    HRESULT hrVS = D3DReadFileToBlob(L"Resources/Shaders/ObjectVS.cso", vsBlob.GetAddressOf());
    if (SUCCEEDED(hrVS))
    {
        device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                                   m_vertexShader.ReleaseAndGetAddressOf());
    }

    HRESULT hrPS = D3DReadFileToBlob(L"Resources/Shaders/ObjectPS.cso", psBlob.GetAddressOf());
    if (SUCCEEDED(hrPS))
    {
        device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                                  m_pixelShader.ReleaseAndGetAddressOf());
    }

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

    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    desc.ByteWidth = sizeof(TransformBufferData);
    device->CreateBuffer(&desc, nullptr, m_transformBuffer.ReleaseAndGetAddressOf());
    desc.ByteWidth = sizeof(LightBufferData);
    device->CreateBuffer(&desc, nullptr, m_lightBuffer.ReleaseAndGetAddressOf());
    desc.ByteWidth = sizeof(MaterialBuffer);
    device->CreateBuffer(&desc, nullptr, m_materialBuffer.ReleaseAndGetAddressOf());
}

void InteractUI::Render(GameContext& context, const DirectX::XMFLOAT3& position, DirectX::CXMMATRIX view,
                        DirectX::CXMMATRIX proj)
{
    if (!m_model)
        return;

    m_angle += 0.05f;
    float hover = sin(m_angle) * 0.1f; // 上下運動も少し控えめに

    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // ==========================================
    // ★ サイズを5分の1 (0.2f) にし、高さを少し下げる (1.5f -> 0.6f)
    // ==========================================
    DirectX::SimpleMath::Matrix world =
        DirectX::SimpleMath::Matrix::CreateScale(0.2f) * DirectX::SimpleMath::Matrix::CreateRotationY(m_angle) *
        DirectX::SimpleMath::Matrix::CreateTranslation(position.x, position.y + 0.6f + hover, position.z);

    TransformBufferData tb;
    tb.world = DirectX::XMMatrixTranspose(world);
    tb.view = DirectX::XMMatrixTranspose(view);
    tb.projection = DirectX::XMMatrixTranspose(proj);
    deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

    LightBufferData lb;
    lb.cameraPos = position;
    lb.parallaxScale = 0.0f;
    lb.torchPos = position;
    lb.lightRange = 10.0f;
    lb.lightColor = DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f);
    lb.time = 0.0f;
    deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &lb, 0, 0);

    MaterialBuffer mat;
    mat.metallic = 0.0f;
    mat.smoothness = 0.5f;
    mat.lightIntensity = 3.0f;
    deviceContext->UpdateSubresource(m_materialBuffer.Get(), 0, nullptr, &mat, 0, 0);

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