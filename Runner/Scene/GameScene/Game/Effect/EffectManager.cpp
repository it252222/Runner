#include "pch.h" 
#include "EffectManager.h"
#include <d3dcompiler.h>
#include <DDSTextureLoader.h>
#include <cmath>
#include <cstdlib>

#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace
{
    inline float RandomFloat(float min, float max)
    {
        if (min >= max)
            return min;
        float r = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        return min + r * (max - min);
    }
}

void EffectManager::Initialize(ID3D11Device* device, ID3D11DeviceContext* context)
{
    m_states = std::make_unique<CommonStates>(device);

    HRESULT hrTex =
        CreateDDSTextureFromFile(device, L"Resources/Textures/Shadow.dds", nullptr, m_texture.ReleaseAndGetAddressOf());
    if (FAILED(hrTex))
        OutputDebugStringW(L"エラー: Shadow.dds が読み込めません。\n");

    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.Usage = D3D11_USAGE_DYNAMIC;
    vbDesc.ByteWidth = sizeof(ParticleVertex) * MAX_PARTICLES;
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    device->CreateBuffer(&vbDesc, nullptr, m_vertexBuffer.ReleaseAndGetAddressOf());

    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DEFAULT;
    cbDesc.ByteWidth = sizeof(GSConstantBuffer);
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    device->CreateBuffer(&cbDesc, nullptr, m_constantBuffer.ReleaseAndGetAddressOf());

    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, gsBlob, psBlob;
    D3DReadFileToBlob(L"Resources/Shaders/ParticleVS.cso", vsBlob.GetAddressOf());
    D3DReadFileToBlob(L"Resources/Shaders/ParticleGS.cso", gsBlob.GetAddressOf());
    D3DReadFileToBlob(L"Resources/Shaders/ParticlePS.cso", psBlob.GetAddressOf());

    if (vsBlob)
        device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                                   m_vertexShader.ReleaseAndGetAddressOf());
    if (gsBlob)
        device->CreateGeometryShader(gsBlob->GetBufferPointer(), gsBlob->GetBufferSize(), nullptr,
                                     m_geometryShader.ReleaseAndGetAddressOf());
    if (psBlob)
        device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                                  m_pixelShader.ReleaseAndGetAddressOf());

    if (vsBlob)
    {
        D3D11_INPUT_ELEMENT_DESC layout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 1, DXGI_FORMAT_R32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0}};
        device->CreateInputLayout(layout, static_cast<UINT>(ARRAYSIZE(layout)), vsBlob->GetBufferPointer(),
                                  vsBlob->GetBufferSize(), m_inputLayout.ReleaseAndGetAddressOf());
    }
}

// どんな形・色の組み合わせでも処理できる最強の汎用ロジック！
void EffectManager::PlayEffect(const Vector3& worldPos, const EffectConfig& config, DirectX::SimpleMath::Color color)
{
    for (int i = 0; i < config.numParticles; ++i)
    {
        if (m_particles.size() >= MAX_PARTICLES)
            break;

        Particle p;
        p.worldPos = worldPos;
        p.worldPos.y += config.offsetY;

        float angle = 0.0f;
        float speed = RandomFloat(config.speedMin, config.speedMax);

        switch (config.shape)
        {
            case EffectShape::Ring:
                // 360度に均等に配置して広がる
                angle = (i / static_cast<float>(config.numParticles)) * DirectX::XM_2PI;
                p.velocityX = std::cos(angle) * speed;
                p.velocityZ = std::sin(angle) * speed;
                p.velocityY = RandomFloat(config.velYMin, config.velYMax);
                break;

            case EffectShape::Sphere:
                // 全方位にランダムな角度で弾け飛ぶ
                angle = RandomFloat(0.0f, DirectX::XM_2PI);
                p.velocityX = std::cos(angle) * speed;
                p.velocityZ = std::sin(angle) * speed;
                p.velocityY = RandomFloat(config.velYMin, config.velYMax);
                break;

            case EffectShape::Fountain:
                // 横への広がりを抑え、上方向への勢いを強くする
                angle = RandomFloat(0.0f, DirectX::XM_2PI);
                p.velocityX = std::cos(angle) * (speed * config.spread);
                p.velocityZ = std::sin(angle) * (speed * config.spread);
                p.velocityY = RandomFloat(config.velYMin, config.velYMax);
                break;
        }

        p.maxLifeTime = RandomFloat(config.lifeMin, config.lifeMax);
        p.lifeTime = p.maxLifeTime;
        p.scale = RandomFloat(config.scaleMin, config.scaleMax);

        // 色を適用
        p.color = color;

        m_particles.push_back(p);
    }
}
void EffectManager::Update(GameContext& context)
{
    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    for (auto it = m_particles.begin(); it != m_particles.end();)
    {
        it->lifeTime -= dt;
        if (it->lifeTime <= 0.0f)
        {
            it = m_particles.erase(it);
        }
        else
        {
            it->velocityX *= 0.95f;
            it->velocityZ *= 0.95f;
            it->worldPos.x += it->velocityX * dt;
            it->worldPos.y += it->velocityY * dt;
            it->worldPos.z += it->velocityZ * dt;
            ++it;
        }
    }
}

void EffectManager::Render(GameContext& context, CXMMATRIX view, CXMMATRIX proj, const XMFLOAT3& cameraPos)
{
    if (m_particles.empty() || !m_vertexShader || !m_geometryShader || !m_pixelShader)
        return;

    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(deviceContext->Map(m_vertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
    {
        ParticleVertex* vertices = (ParticleVertex*)mapped.pData;
        for (size_t i = 0; i < m_particles.size(); ++i)
        {
            vertices[i].pos = m_particles[i].worldPos;
            vertices[i].size = m_particles[i].scale;
            vertices[i].color = m_particles[i].color;
            vertices[i].color.w *= (m_particles[i].lifeTime / m_particles[i].maxLifeTime);
        }
        deviceContext->Unmap(m_vertexBuffer.Get(), 0);
    }

    GSConstantBuffer cb;
    cb.View = XMMatrixTranspose(view);
    cb.Projection = XMMatrixTranspose(proj);
    cb.CameraPos = cameraPos;
    deviceContext->UpdateSubresource(m_constantBuffer.Get(), 0, nullptr, &cb, 0, 0);

    deviceContext->OMSetBlendState(m_states->Additive(), nullptr, 0xFFFFFFFF);
    deviceContext->OMSetDepthStencilState(m_states->DepthNone(), 0);
    deviceContext->RSSetState(m_states->CullNone());

    UINT stride = sizeof(ParticleVertex);
    UINT offset = 0;
    deviceContext->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    deviceContext->IASetInputLayout(m_inputLayout.Get());
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    deviceContext->GSSetShader(m_geometryShader.Get(), nullptr, 0);
    deviceContext->GSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
    deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);

    if (m_texture)
    {
        deviceContext->PSSetShaderResources(0, 1, m_texture.GetAddressOf());
        auto sampler = m_states->LinearWrap();
        deviceContext->PSSetSamplers(0, 1, &sampler);
    }

    deviceContext->Draw((UINT)m_particles.size(), 0);

    deviceContext->GSSetShader(nullptr, nullptr, 0);
    deviceContext->OMSetBlendState(m_states->Opaque(), nullptr, 0xFFFFFFFF);
    deviceContext->OMSetDepthStencilState(m_states->DepthDefault(), 0);
}