#include "pch.h"
#include "Floor.h"
#include <d3dcompiler.h>
#include <WICTextureLoader.h>
#pragma comment(lib, "d3dcompiler.lib")

Floor::Floor() : m_parallaxScale(0.03f)
{
}

void Floor::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    // 1. 頂点データ
    Vertex vertices[] = {
        {{-2.0f, 0.0f, 2.0f}, {0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},
        {{2.0f, 0.0f, 2.0f}, {1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},
        {{-2.0f, 0.0f, -2.0f}, {0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},
        {{-2.0f, 0.0f, -2.0f}, {0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},
        {{2.0f, 0.0f, 2.0f}, {1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},
        {{2.0f, 0.0f, -2.0f}, {1.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},
    };

    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = sizeof(vertices);
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit = {vertices};
    device->CreateBuffer(&vbd, &vinit, m_vertexBuffer.GetAddressOf());

    // 2. 定数バッファ作成
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    cbd.ByteWidth = sizeof(TransformConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_transformCB.GetAddressOf());
    cbd.ByteWidth = sizeof(LightConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_lightCB.GetAddressOf());

    // 3. シェーダーコンパイル
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob, errorBlob;
    HRESULT hr = D3DCompileFromFile(L"Shaders/Floor.hlsl", nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, "VS", "vs_5_0",
                                    0, 0, vsBlob.GetAddressOf(), errorBlob.GetAddressOf());
    if (FAILED(hr)) {
        if (errorBlob) OutputDebugStringA((char*)errorBlob->GetBufferPointer());
        return;
    }
    device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, m_vertexShader.GetAddressOf());

    hr = D3DCompileFromFile(L"Shaders/Floor.hlsl", nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, "PS", "ps_5_0", 0, 0,
                            psBlob.GetAddressOf(), errorBlob.GetAddressOf());
    if (FAILED(hr)) {
        if (errorBlob) OutputDebugStringA((char*)errorBlob->GetBufferPointer());
        return;
    }
    device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, m_pixelShader.GetAddressOf());

    // 4. インプットレイアウト
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    device->CreateInputLayout(layout, ARRAYSIZE(layout), vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), m_inputLayout.GetAddressOf());

    // 5. 基本テクスチャ読み込み
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/wall_diffuse.png", nullptr, m_colorSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/wall_normal.png", nullptr, m_normalSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/DisplacementMap.png", nullptr, m_heightSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/AmbientOcclusionMap.png", nullptr, m_aoSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/puddle_mask (2).png", nullptr, m_puddleMaskSRV.GetAddressOf());

    // =========================================================
    // ★ 6. 追加：反射用キャンバス（テクスチャ＆深度バッファ）の作成
    // =========================================================
    UINT width = 1280;
    UINT height = 720;

    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = width;
    texDesc.Height = height;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    device->CreateTexture2D(&texDesc, nullptr, m_reflectionTexture.GetAddressOf());
    device->CreateRenderTargetView(m_reflectionTexture.Get(), nullptr, m_reflectionRTV.GetAddressOf());
    device->CreateShaderResourceView(m_reflectionTexture.Get(), nullptr, m_reflectionSRV.GetAddressOf());

    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = width;
    depthDesc.Height = height;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthTex;
    device->CreateTexture2D(&depthDesc, nullptr, depthTex.GetAddressOf());
    device->CreateDepthStencilView(depthTex.Get(), nullptr, m_reflectionDSV.GetAddressOf());
}

void Floor::Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                   float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                   DirectX::CXMMATRIX proj, DirectX::CXMMATRIX world)
{
    if (!m_vertexBuffer || !m_transformCB || !m_lightCB || !m_colorSRV || !m_normalSRV || !m_heightSRV || !m_aoSRV || !m_reflectionSRV)
        return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    D3D11_MAPPED_SUBRESOURCE mappedResource;
    if (SUCCEEDED(context->Map(m_transformCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource))) {
        auto cb = reinterpret_cast<TransformConstantBuffer*>(mappedResource.pData);
        DirectX::XMStoreFloat4x4(&cb->world, DirectX::XMMatrixTranspose(world));
        DirectX::XMStoreFloat4x4(&cb->view, DirectX::XMMatrixTranspose(view));
        DirectX::XMStoreFloat4x4(&cb->projection, DirectX::XMMatrixTranspose(proj));
        context->Unmap(m_transformCB.Get(), 0);
    }

    if (SUCCEEDED(context->Map(m_lightCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource))) {
        auto cb = reinterpret_cast<LightConstantBuffer*>(mappedResource.pData);
        cb->cameraPos = cameraPos;
        cb->parallaxScale = m_parallaxScale;
        cb->torchPos = torchPos;
        cb->lightRange = torchRange;
        cb->lightColor = torchColor;
        cb->time = static_cast<float>(gameContext.timer.GetTotalSeconds());
        context->Unmap(m_lightCB.Get(), 0);
    }

    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    context->IASetInputLayout(m_inputLayout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);
    context->RSSetState(gameContext.commonStates.CullCounterClockwise());

    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, m_transformCB.GetAddressOf());

    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    context->PSSetConstantBuffers(1, 1, m_lightCB.GetAddressOf());

    // =========================================================
    // ★修正：t4 に反射用テクスチャ (m_reflectionSRV) を送る
    // =========================================================
    ID3D11ShaderResourceView* srvs[] = {
        m_colorSRV.Get(), 
        m_normalSRV.Get(), 
        m_heightSRV.Get(), 
        m_aoSRV.Get(), 
        m_reflectionSRV.Get(),
        m_puddleMaskSRV.Get()
    };
    context->PSSetShaderResources(0, 6, srvs);

    auto sampler = gameContext.commonStates.LinearWrap();
    context->PSSetSamplers(0, 1, &sampler);

    context->Draw(6, 0);
}