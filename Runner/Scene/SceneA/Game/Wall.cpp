#include "pch.h"
#include "Wall.h"
#include <d3dcompiler.h>
#include <WICTextureLoader.h>
#pragma comment(lib, "d3dcompiler.lib")

// ここで構造体を定義することで、Render関数内からも認識可能にする
struct TransformConstantBuffer
{
    DirectX::XMFLOAT4X4 world;
    DirectX::XMFLOAT4X4 view;
    DirectX::XMFLOAT4X4 projection;
};

struct LightConstantBuffer
{
    DirectX::XMFLOAT3 cameraPos;
    float parallaxScale;
    DirectX::XMFLOAT3 torchPos;
    float lightRange;
    DirectX::XMFLOAT3 lightColor;
    float time;
};

Wall::Wall() : m_parallaxScale(0.03f)
{
}

void Wall::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    // 1. 頂点データ
    Vertex vertices[] = {
        {{-2.0f, 2.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 0.0f}},
        {{2.0f, 2.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 0.0f}},
        {{-2.0f, -2.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 0.0f}},
        {{-2.0f, -2.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 0.0f}},
        {{2.0f, 2.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 0.0f}},
        {{2.0f, -2.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f, 0.0f}},
    };
    D3D11_BUFFER_DESC vbd = {sizeof(vertices), D3D11_USAGE_DEFAULT, D3D11_BIND_VERTEX_BUFFER};
    D3D11_SUBRESOURCE_DATA vinit = {vertices};
    device->CreateBuffer(&vbd, &vinit, m_vertexBuffer.GetAddressOf());

    // 2. 定数バッファ作成
    D3D11_BUFFER_DESC cbd = {0, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE};
    cbd.ByteWidth = sizeof(TransformConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_transformCB.GetAddressOf());
    cbd.ByteWidth = sizeof(LightConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_lightCB.GetAddressOf());

    // 3. シェーダーコンパイル
    // --- VS (頂点シェーダー) のコンパイル ---
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob, err;

    HRESULT hr = D3DCompileFromFile(L"Shaders/Wall.hlsl", nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, "VS", "vs_5_0", 0,
                                    0, vsBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr))
    {
        if (err)
            OutputDebugStringA((char*)err->GetBufferPointer());
        return;
    }
    if (!vsBlob)
        return;

    device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                               m_vertexShader.GetAddressOf());

    // =========================================================
    // ★ 修正箇所：インプットレイアウトの作成を追加
    // =========================================================
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    device->CreateInputLayout(layout, ARRAYSIZE(layout), vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                              m_inputLayout.GetAddressOf());
    // =========================================================

    // --- PS (ピクセルシェーダー) のコンパイル ---
    hr = D3DCompileFromFile(L"Shaders/Wall.hlsl", nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, "PS", "ps_5_0", 0, 0,
                            psBlob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr))
    {
        if (err)
            OutputDebugStringA((char*)err->GetBufferPointer());
        return;
    }
    if (!psBlob)
        return;

    device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                              m_pixelShader.GetAddressOf());

    // 4. テクスチャ
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/wall_diffuse.png", nullptr,
                                      m_colorSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/wall_normal.png", nullptr,
                                      m_normalSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/DisplacementMap.png", nullptr,
                                      m_heightSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/AmbientOcclusionMap.png", nullptr,
                                      m_aoSRV.GetAddressOf());
}

void Wall::Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                  float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                  DirectX::CXMMATRIX proj, DirectX::CXMMATRIX world)
{
    if (!m_colorSRV || !m_normalSRV || !m_heightSRV || !m_aoSRV)
        return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    // 定数バッファ更新
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(context->Map(m_transformCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
    {
        auto cb = (TransformConstantBuffer*)mapped.pData;
        DirectX::XMStoreFloat4x4(&cb->world, DirectX::XMMatrixTranspose(world));
        DirectX::XMStoreFloat4x4(&cb->view, DirectX::XMMatrixTranspose(view));
        DirectX::XMStoreFloat4x4(&cb->projection, DirectX::XMMatrixTranspose(proj));
        context->Unmap(m_transformCB.Get(), 0);
    }
    if (SUCCEEDED(context->Map(m_lightCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
    {
        auto cb = (LightConstantBuffer*)mapped.pData;
        cb->cameraPos = cameraPos;
        cb->parallaxScale = m_parallaxScale;
        cb->torchPos = torchPos;
        cb->lightRange = torchRange;
        cb->lightColor = torchColor;
        context->Unmap(m_lightCB.Get(), 0);
    }

    // 描画ステート設定
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    context->IASetInputLayout(m_inputLayout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, m_transformCB.GetAddressOf());
    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    context->PSSetConstantBuffers(1, 1, m_lightCB.GetAddressOf());

    ID3D11ShaderResourceView* srvs[] = {m_colorSRV.Get(), m_normalSRV.Get(), m_heightSRV.Get(), m_aoSRV.Get()};
    context->PSSetShaderResources(0, 4, srvs);
    auto sampler = gameContext.commonStates.LinearWrap();
    context->PSSetSamplers(0, 1, &sampler);

    context->Draw(6, 0);
}