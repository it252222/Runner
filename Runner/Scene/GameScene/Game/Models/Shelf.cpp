#include "pch.h"
#include "Shelf.h"
#include <Effects.h>
#include <d3dcompiler.h> // ★ D3DReadFileToBlob に使用
#include <VertexTypes.h>
#pragma comment(lib, "d3dcompiler.lib")

Shelf::Shelf()
{
}

void Shelf::Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                       DirectX::SimpleMath::Vector3 rotation)
{
    m_position = position;
    m_rotation = rotation;

    // 当たり判定の設定
    DirectX::XMFLOAT3 center = position;
    center.y += 1.0f;
    DirectX::XMFLOAT3 extents = DirectX::XMFLOAT3(0.8f, 1.0f, 0.3f);
    DirectX::XMVECTOR quat = DirectX::XMQuaternionRotationRollPitchYaw(rotation.x, rotation.y, rotation.z);
    DirectX::XMFLOAT4 orientation;
    DirectX::XMStoreFloat4(&orientation, quat);
    m_collider = DirectX::BoundingOrientedBox(center, extents, orientation);

    // モデルの読み込み
    DirectX::EffectFactory fx(context.deviceResources.GetD3DDevice());
    fx.SetDirectory(L"Resources/Models");
    m_model = DirectX::Model::CreateFromCMO(context.deviceResources.GetD3DDevice(), L"Resources/Models/shelf.cmo", fx);

    auto device = context.deviceResources.GetD3DDevice();

    // ★ 自作のReadCsoDataを廃止し、標準のD3DReadFileToBlobで高速読み込み
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;

    HRESULT hrVS = D3DReadFileToBlob(L"Resources/Shaders/ObjectVS.cso", vsBlob.GetAddressOf());
    if (SUCCEEDED(hrVS))
    {
        device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                                   m_vertexShader.ReleaseAndGetAddressOf());
    }
    else
    {
        OutputDebugStringW(L"エラー: Resources/Shaders/ObjectVS.cso が見つかりません。\n");
    }

    HRESULT hrPS = D3DReadFileToBlob(L"Resources/Shaders/ObjectPS.cso", psBlob.GetAddressOf());
    if (SUCCEEDED(hrPS))
    {
        device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                                  m_pixelShader.ReleaseAndGetAddressOf());
    }
    else
    {
        OutputDebugStringW(L"エラー: Resources/Shaders/ObjectPS.cso が見つかりません。\n");
    }

    // モデルの頂点構造に合わせたインプットレイアウトを生成する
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

    // 3つの定数バッファを作成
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

void Shelf::Update(GameContext& context)
{
    context;
}

void Shelf::Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                   float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                   DirectX::CXMMATRIX proj)
{
    if (m_model)
    {
        auto deviceContext = context.deviceResources.GetD3DDeviceContext();

        // 裏返り対策スケール(-1.0f)込みのワールド行列
        DirectX::SimpleMath::Matrix world =
            DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z) *
            DirectX::SimpleMath::Matrix::CreateTranslation(m_position);

        TransformBufferData tb;
        tb.world = DirectX::XMMatrixTranspose(world);
        tb.view = DirectX::XMMatrixTranspose(view);
        tb.projection = DirectX::XMMatrixTranspose(proj);
        deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

        LightBufferData lb;
        lb.cameraPos = cameraPos;
        lb.parallaxScale = 0.0f;
        lb.torchPos = torchPos;
        lb.lightRange = torchRange;
        lb.lightColor = torchColor;
        lb.time = 0.0f;
        deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &lb, 0, 0);

        MaterialBuffer mat;
        mat.metallic = 0.0f;   // 金属光沢はゼロ
        mat.smoothness = 0.1f; // ツヤ
        mat.lightIntensity = 2.0f;
        deviceContext->UpdateSubresource(m_materialBuffer.Get(), 0, nullptr, &mat, 0, 0);

        m_model->Draw(deviceContext, context.commonStates, world, view, proj, false,
                      [&]()
                      {
                          if (m_vertexShader)
                              deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
                          if (m_pixelShader)
                              deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);
                          if (m_inputLayout)
                              deviceContext->IASetInputLayout(m_inputLayout.Get());

                          ID3D11Buffer* buffers[] = {m_transformBuffer.Get(), m_lightBuffer.Get(),
                                                     m_materialBuffer.Get()};
                          deviceContext->VSSetConstantBuffers(0, 3, buffers);
                          deviceContext->PSSetConstantBuffers(0, 3, buffers);
                      });
    }
}