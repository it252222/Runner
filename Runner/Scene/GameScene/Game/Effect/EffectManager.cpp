#include "pch.h"
#include "EffectManager.h"
#include <d3dcompiler.h>
#include <DDSTextureLoader.h>
#include <cmath>
#include <cstdlib>

#pragma comment(lib, "d3dcompiler.lib")

// プリセット設定の実体定義
namespace EffectPresets
{
    // 輪っか状に広がるエフェクト設定
    const EffectConfig Ring = {
        36, // パーティクル数
        1.5f,
        2.5f, // 広がるスピード
        0.5f,
        1.0f, // 上昇スピード
        0.5f,
        0.8f, // 寿命
        0.1f,
        0.2f,              // 大きさ
        EffectShape::Ring, // 形状
        0.1f,              // 高さのオフセット
        1.0f               // 散らばり幅
    };

    // キラキラと全方位にランダムに弾けるエフェクト設定
    const EffectConfig Sparkle = {
        24, // パーティクル数
        0.5f,
        1.5f, // 広がるスピード
        0.5f,
        1.5f, // 上昇スピード
        0.5f,
        1.0f, // 寿命
        0.05f,
        0.15f,               // 大きさ
        EffectShape::Sphere, // 形状
        0.3f,                // 高さのオフセット
        1.0f                 // 散らばり幅
    };

    // 素早く飛び散ってすぐに消える飛沫エフェクト設定
    const EffectConfig Splash = {
        20, // パーティクル数
        2.0f,
        4.0f, // 広がるスピード
        -0.5f,
        1.0f, // 上昇スピード
        0.2f,
        0.4f, // 寿命
        0.05f,
        0.1f,                // 大きさ
        EffectShape::Sphere, // 形状
        0.2f,                // 高さのオフセット
        1.0f                 // 散らばり幅
    };

    // 噴水のように上方向へ吹き出すエフェクト設定
    const EffectConfig Fountain = {
        30, // パーティクル数
        0.5f,
        1.0f, // 広がるスピード
        2.5f,
        4.0f, // 上昇スピード
        0.6f,
        1.2f, // 寿命
        0.05f,
        0.1f,                  // 大きさ
        EffectShape::Fountain, // 形状
        0.1f,                  // 高さのオフセット
        2.0f                   // 散らばり幅
    };
}

namespace
{
    // 指定された範囲内でランダムな浮動小数点数を生成するヘルパー関数
    inline float RandomFloat(float min, float max)
    {
        if (min >= max)
            return min;
        float r = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        return min + r * (max - min);
    }
}

/**
 * @brief エフェクトマネージャーを初期化し、テクスチャ、バッファ、シェーダー群を読み込む
 */
void EffectManager::Initialize(ID3D11Device* device, ID3D11DeviceContext* /*context*/)
{
    m_particles.reserve(MAX_PARTICLES);

    // パーティクル用テクスチャの読み込み
    HRESULT hrTex = DirectX::CreateDDSTextureFromFile(device, L"Resources/Textures/Shadow.dds", nullptr,
                                                      m_texture.ReleaseAndGetAddressOf());
    if (FAILED(hrTex))
        OutputDebugStringW(L"エラー: Shadow.dds が読み込めません。\n");

    // パーティクル頂点用のダイナミック頂点バッファを生成
    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.Usage = D3D11_USAGE_DYNAMIC;
    vbDesc.ByteWidth = sizeof(ParticleVertex) * MAX_PARTICLES;
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    device->CreateBuffer(&vbDesc, nullptr, m_vertexBuffer.ReleaseAndGetAddressOf());

    // ジオメトリシェーダー用の定数バッファを生成
    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DEFAULT;
    cbDesc.ByteWidth = sizeof(GSConstantBuffer);
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    device->CreateBuffer(&cbDesc, nullptr, m_constantBuffer.ReleaseAndGetAddressOf());

    // コンパイル済みシェーダーの読み込み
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

    // 頂点入力レイアウトの構築
    if (vsBlob)
    {
        const D3D11_INPUT_ELEMENT_DESC layout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 1, DXGI_FORMAT_R32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0}};
        device->CreateInputLayout(layout, static_cast<UINT>(ARRAYSIZE(layout)), vsBlob->GetBufferPointer(),
                                  vsBlob->GetBufferSize(), m_inputLayout.ReleaseAndGetAddressOf());
    }
}

/**
 * @brief 指定された位置と設定で新しくパーティクル群を発生させる
 *
 * @param worldPos ワールド座標での発生位置
 * @param config エフェクトの設定
 * @param color パーティクルの色
 */
void EffectManager::PlayEffect(const DirectX::SimpleMath::Vector3& worldPos, const EffectConfig& config,
                               DirectX::SimpleMath::Color color)
{
    if (config.numParticles <= 0 || m_particles.size() >= MAX_PARTICLES)
        return;

    const float invNumParticles =
        (config.shape == EffectShape::Ring) ? (DirectX::XM_2PI / static_cast<float>(config.numParticles)) : 0.0f;

    for (int i = 0; i < config.numParticles; ++i)
    {
        // 最大パーティクル数に達している場合は生成を中断
        if (m_particles.size() >= MAX_PARTICLES)
            break;

        Particle p;
        p.worldPos = worldPos;
        p.worldPos.y += config.offsetY;

        float angle = 0.0f;
        float speed = RandomFloat(config.speedMin, config.speedMax);

        // エフェクトの形状に応じた初速度の計算
        switch (config.shape)
        {
            case EffectShape::Ring:
                // 360度に均等な角度で放射状に広げる
                angle = i * invNumParticles;
                p.velocityX = std::cos(angle) * speed;
                p.velocityZ = std::sin(angle) * speed;
                p.velocityY = RandomFloat(config.velYMin, config.velYMax);
                break;

            case EffectShape::Sphere:
                // 全方位に向けて弾け飛ぶ
                angle = RandomFloat(0.0f, DirectX::XM_2PI);
                p.velocityX = std::cos(angle) * speed;
                p.velocityZ = std::sin(angle) * speed;
                p.velocityY = RandomFloat(config.velYMin, config.velYMax);
                break;

            case EffectShape::Fountain:
                // 横方向への広がりを抑え、上方向への勢いを強めた噴水状の動き
                angle = RandomFloat(0.0f, DirectX::XM_2PI);
                p.velocityX = std::cos(angle) * (speed * config.spread);
                p.velocityZ = std::sin(angle) * (speed * config.spread);
                p.velocityY = RandomFloat(config.velYMin, config.velYMax);
                break;
        }

        // 寿命、スケール、カラーの初期化
        p.maxLifeTime = RandomFloat(config.lifeMin, config.lifeMax);
        p.lifeTime = p.maxLifeTime;
        p.scale = RandomFloat(config.scaleMin, config.scaleMax);
        p.color = color;

        m_particles.push_back(p);
    }
}

/**
 * @brief すべてのアクティブなパーティクルの位置、速度、寿命を更新する
 *
 * @param context ゲームコンテキスト
 */
void EffectManager::Update(GameContext& context)
{
    if (m_particles.empty())
        return;

    float dt = static_cast<float>(context.timer.GetElapsedSeconds());

    size_t i = 0;
    while (i < m_particles.size())
    {
        Particle& p = m_particles[i];
        p.lifeTime -= dt;
        if (p.lifeTime <= 0.0f)
        {
            // 寿命が尽きたパーティクルをリストから削除（末尾要素とのスワップでO(1)削除）
            p = m_particles.back();
            m_particles.pop_back();
        }
        else
        {
            // 空気抵抗による速度減衰を適用
            p.velocityX *= 0.95f;
            p.velocityZ *= 0.95f;

            // 速度に基づいてワールド位置を更新
            p.worldPos.x += p.velocityX * dt;
            p.worldPos.y += p.velocityY * dt;
            p.worldPos.z += p.velocityZ * dt;
            ++i;
        }
    }
}

/**
 * @brief ジオメトリシェーダーとポイントリストプリミティブを使用して、すべてのパーティクルを描画する
 *
 * @param context ゲームコンテキスト
 * @param view ビュー行列
 * @param proj 射影行列
 * @param cameraPos カメラのワールド座標
 */
void EffectManager::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                           const DirectX::XMFLOAT3& cameraPos)
{
    if (m_particles.empty() || !m_vertexShader || !m_geometryShader || !m_pixelShader)
        return;

    auto deviceContext = context.deviceResources.GetD3DDeviceContext();
    auto& states = context.commonStates;

    // 頂点バッファをマップして最新のパーティクルデータをGPUに転送
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(deviceContext->Map(m_vertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
    {
        auto* vertices = static_cast<ParticleVertex*>(mapped.pData);
        const size_t count = m_particles.size();
        for (size_t i = 0; i < count; ++i)
        {
            const Particle& p = m_particles[i];
            vertices[i].pos = p.worldPos;
            vertices[i].size = p.scale;
            vertices[i].color = p.color;
            vertices[i].color.w *= (p.lifeTime / p.maxLifeTime);
        }
        deviceContext->Unmap(m_vertexBuffer.Get(), 0);
    }

    // ジオメトリシェーダー用定数バッファの更新
    GSConstantBuffer cb;
    cb.View = XMMatrixTranspose(view);
    cb.Projection = XMMatrixTranspose(proj);
    cb.CameraPos = cameraPos;
    cb.padding = 0.0f;
    deviceContext->UpdateSubresource(m_constantBuffer.Get(), 0, nullptr, &cb, 0, 0);

    // 描画ステートの設定
    deviceContext->OMSetBlendState(states.Additive(), nullptr, 0xFFFFFFFF);
    deviceContext->OMSetDepthStencilState(states.DepthNone(), 0);
    deviceContext->RSSetState(states.CullNone());

    // 頂点バッファとプリミティブトポロジの設定
    UINT stride = sizeof(ParticleVertex);
    UINT offset = 0;
    deviceContext->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    deviceContext->IASetInputLayout(m_inputLayout.Get());
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    // シェーダーおよび定数バッファのバインド
    deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    deviceContext->GSSetShader(m_geometryShader.Get(), nullptr, 0);
    deviceContext->GSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
    deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);

    // テクスチャとサンプラーの設定
    if (m_texture)
    {
        deviceContext->PSSetShaderResources(0, 1, m_texture.GetAddressOf());
        auto sampler = states.LinearWrap();
        deviceContext->PSSetSamplers(0, 1, &sampler);
    }

    // パーティクルの描画実行
    deviceContext->Draw(static_cast<UINT>(m_particles.size()), 0);

    // ステートの復元
    deviceContext->GSSetShader(nullptr, nullptr, 0);
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    deviceContext->OMSetBlendState(states.Opaque(), nullptr, 0xFFFFFFFF);
    deviceContext->OMSetDepthStencilState(states.DepthDefault(), 0);
}