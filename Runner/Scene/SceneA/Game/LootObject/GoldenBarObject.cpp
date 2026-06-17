#include "pch.h"
#include "GoldenBarObject.h"
#include <Effects.h>
#include <fstream>
#include <vector>
#include <DDSTextureLoader.h>

namespace
{
    std::vector<char> ReadCsoData(const std::wstring& filename)
    {
        const std::wstring paths[] = {
            filename,
            L"x64/Debug/" + filename,
            L"../x64/Debug/" + filename,
            L"x64/Release/" + filename,
            L"../x64/Release/" + filename,
        };
        for (const auto& path : paths)
        {
            std::ifstream file(path, std::ios::binary | std::ios::ate);
            if (file.is_open())
            {
                auto size = file.tellg();
                std::vector<char> data(size);
                file.seekg(0, std::ios::beg);
                file.read(data.data(), size);
                return data;
            }
        }
        OutputDebugStringW((L"★エラー: シェーダーが見つかりません -> " + filename + L"\n").c_str());
        return {};
    }
}

void GoldenBarObject::Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                                 DirectX::SimpleMath::Vector3 rotation)
{
    m_position = position;
    m_rotation = rotation;
    m_collider = DirectX::BoundingSphere(position, 3.0f);

    auto device = context.deviceResources.GetD3DDevice();

    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");
    m_model = DirectX::Model::CreateFromCMO(device, L"Resources/Models/GoldenBar.cmo", fx);

    // DDSテクスチャの読み込み
    DirectX::CreateDDSTextureFromFile(device, L"Resources/Models/GoldenBer.jpg.dds", nullptr,
                                      m_texture.ReleaseAndGetAddressOf());

    auto vsData = ReadCsoData(L"ObjectVS.cso");
    if (!vsData.empty())
    {
        device->CreateVertexShader(vsData.data(), vsData.size(), nullptr, m_vertexShader.ReleaseAndGetAddressOf());
    }

    auto psData = ReadCsoData(L"Object.cso");
    if (!psData.empty())
    {
        device->CreatePixelShader(psData.data(), psData.size(), nullptr, m_pixelShader.ReleaseAndGetAddressOf());
    }

    if (!vsData.empty() && m_model)
    {
        const D3D11_INPUT_ELEMENT_DESC manualLayout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
             0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
             0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0}};

        device->CreateInputLayout(manualLayout, 5, vsData.data(), vsData.size(),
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

void GoldenBarObject::Render(GameContext& context, const DirectX::XMFLOAT3& torchPos,
                             const DirectX::XMFLOAT3& torchColor, float torchRange, const DirectX::XMFLOAT3& cameraPos,
                             DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    if (m_model)
    {
        auto deviceContext = context.deviceResources.GetD3DDeviceContext();

        auto scale = DirectX::SimpleMath::Matrix::CreateScale(0.5f, 0.5f, 0.5f);
        auto rot = DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z);
        auto pos = DirectX::SimpleMath::Matrix::CreateTranslation(m_position);

        DirectX::SimpleMath::Matrix world = scale * rot * pos;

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
        mat.metallic = 0.4f;
        mat.smoothness = 0.3f;
        mat.lightIntensity = 10.0f;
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
                          else
                          {
                              ID3D11ShaderResourceView* nullSRV[1] = {nullptr};
                              deviceContext->PSSetShaderResources(0, 1, nullSRV);
                          }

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