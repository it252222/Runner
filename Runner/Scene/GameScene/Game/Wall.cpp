#include "pch.h"
#include "Wall.h"
#include <d3dcompiler.h>
#include <WICTextureLoader.h>
#pragma comment(lib, "d3dcompiler.lib")

Wall::Wall() : m_parallaxScale(0.03f)
{
}

void Wall::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    (void)context; // 未使用パラメータの警告を回避

    // 1. 頂点データ (コンストラクタを明示して、波括弧の初期化エラーを完全に防ぐ)
    Vertex vertices[] = {
        {DirectX::XMFLOAT3(-2.0f, 2.0f, 0.0f), DirectX::XMFLOAT2(0.0f, 0.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(2.0f, 2.0f, 0.0f), DirectX::XMFLOAT2(1.0f, 0.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(-2.0f, -2.0f, 0.0f), DirectX::XMFLOAT2(0.0f, 1.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(-2.0f, -2.0f, 0.0f), DirectX::XMFLOAT2(0.0f, 1.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(2.0f, 2.0f, 0.0f), DirectX::XMFLOAT2(1.0f, 0.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
        {DirectX::XMFLOAT3(2.0f, -2.0f, 0.0f), DirectX::XMFLOAT2(1.0f, 1.0f), DirectX::XMFLOAT3(0.0f, 0.0f, -1.0f),
         DirectX::XMFLOAT3(1.0f, 0.0f, 0.0f)},
    };

    // サイズ指定に static_cast<UINT> を使い、変換エラーを完全に防ぐ
    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = static_cast<UINT>(sizeof(vertices));
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vinit = {};
    vinit.pSysMem = vertices;

    device->CreateBuffer(&vbd, &vinit, m_vertexBuffer.GetAddressOf());

    // 2. 定数バッファ
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    cbd.ByteWidth = static_cast<UINT>(sizeof(TransformConstantBuffer));
    device->CreateBuffer(&cbd, nullptr, m_transformCB.GetAddressOf());

    cbd.ByteWidth = static_cast<UINT>(sizeof(LightConstantBuffer));
    device->CreateBuffer(&cbd, nullptr, m_lightCB.GetAddressOf());

    // 3. シェーダー読み込み
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;

    if (FAILED(D3DReadFileToBlob(L"Resources/Shaders/ObjectVS.cso", vsBlob.GetAddressOf())))
    {
        OutputDebugStringW(L"エラー: Resources/Shaders/ObjectVS.cso が見つかりません。\n");
        return;
    }
    device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                               m_vertexShader.GetAddressOf());

    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    // ARRAYSIZEの結果も明示的にキャスト
    device->CreateInputLayout(layout, static_cast<UINT>(ARRAYSIZE(layout)), vsBlob->GetBufferPointer(),
                              vsBlob->GetBufferSize(), m_inputLayout.GetAddressOf());

    if (FAILED(D3DReadFileToBlob(L"Resources/Shaders/WallPS.cso", psBlob.GetAddressOf())))
    {
        OutputDebugStringW(L"エラー: Resources/Shaders/WallPS.cso が見つかりません。\n");
        return;
    }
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
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/drip_mask.png", nullptr, m_dripSRV.GetAddressOf());
}

void Wall::Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                  float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                  DirectX::CXMMATRIX proj, DirectX::CXMMATRIX world)
{
    if (!m_colorSRV || !m_normalSRV || !m_heightSRV || !m_aoSRV)
        return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(context->Map(m_transformCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
    {
        auto cb = static_cast<TransformConstantBuffer*>(mapped.pData);
        DirectX::XMStoreFloat4x4(&cb->world, DirectX::XMMatrixTranspose(world));
        DirectX::XMStoreFloat4x4(&cb->view, DirectX::XMMatrixTranspose(view));
        DirectX::XMStoreFloat4x4(&cb->projection, DirectX::XMMatrixTranspose(proj));
        context->Unmap(m_transformCB.Get(), 0);
    }

    if (SUCCEEDED(context->Map(m_lightCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
    {
        auto cb = static_cast<LightConstantBuffer*>(mapped.pData);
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

    // GetAddressOf()の渡し方も安全な配列形式に変更
    ID3D11Buffer* vbs[] = {m_vertexBuffer.Get()};
    context->IASetVertexBuffers(0, 1, vbs, &stride, &offset);

    context->IASetInputLayout(m_inputLayout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);

    ID3D11Buffer* vsCbs[] = {m_transformCB.Get()};
    context->VSSetConstantBuffers(0, 1, vsCbs);

    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);

    ID3D11Buffer* psCbs[] = {m_lightCB.Get()};
    context->PSSetConstantBuffers(1, 1, psCbs);

    ID3D11ShaderResourceView* srvs[] = {m_colorSRV.Get(), m_normalSRV.Get(), m_heightSRV.Get(), m_aoSRV.Get(),
                                        m_dripSRV.Get()};
    context->PSSetShaderResources(0, 5, srvs);

    auto sampler = gameContext.commonStates.LinearWrap();
    ID3D11SamplerState* samplers[] = {sampler};
    context->PSSetSamplers(0, 1, samplers);

    context->Draw(6, 0);
}