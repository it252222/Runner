#pragma once
#include "pch.h"
#include "GameContext.h"
#include <SimpleMath.h>
#include <CommonStates.h>
#include <DirectXColors.h>
#include <wrl/client.h>
#include <vector>

// エフェクトの発生形状リスト
enum class EffectShape
{
    Ring,    // 輪っか状に均等に広がる
    Sphere,  // 全方位にランダムに弾ける
    Fountain // 噴水のように上方向へ吹き出す
};

// エフェクトの設定構造体
struct EffectConfig
{
    int numParticles;         // 発生する数
    float speedMin, speedMax; // 広がるスピード
    float velYMin, velYMax;   // 上昇スピード
    float lifeMin, lifeMax;   // 寿命（秒）
    float scaleMin, scaleMax; // 大きさ
    EffectShape shape;        // 形
    float offsetY;            // 発生する高さのズレ
    float spread = 1.0f;      // 散らばりの幅

};

namespace EffectPresets
{
    // 輪っか状に広がる
    const EffectConfig Ring = 
    {
        36,                // パーティクル数
        1.5f,              // 広がるスピード(最大)
        1.5f,              // 広がるスピード(最小)
        0.5f,              // 上昇スピード(最大)
        0.5f,              // 上昇スピード(最小)
        0.8f,              // 寿命(最大)
        0.8f,              // 寿命(最小)
        0.1f,              // 大きさ(最大)
        0.1f,              // 大きさ(最小)
        EffectShape::Ring, // 形状リストから選択
        0.1f               // 高さのオフセット
    };

    // キラキラとランダムに弾ける
    const EffectConfig Sparkle = 
    {
        24,                  // パーティクル数
        0.5f,                // 広がるスピード(最大
        1.5f,                // 広がるスピード(最小
        0.5f,                // 上昇スピード(最大)
        1.5f,                // 上昇スピード(最小)
        0.5f,                // 寿命(最大)
        1.0f,                // 寿命(最小)
        0.05f,               // 大きさ(最大)
        0.15f,               // 大きさ(最小)
        EffectShape::Sphere, // 形状リストから選択
        0.3f                 // 高さのオフセット
    };

    // 素早く飛び散ってすぐ消える飛沫
    const EffectConfig Splash = 
    {
        20,                  // パーティクル数
        2.0f,                // 広がるスピード(最大
        4.0f,                // 広がるスピード(最小
        -0.5f,               // 上昇スピード(最大)
        1.0f,                // 上昇スピード(最小)
        0.2f,                // 寿命(最大)
        0.4f,                // 寿命(最小)
        0.05f,               // 大きさ(最大)
        0.1f,                // 大きさ(最小)
        EffectShape::Sphere, // 形状リストから選択
        0.2f,                // 高さのオフセット
    };

    const EffectConfig Fountain = 
    {
        30,                    // パーティクル数
        0.5f,                  // 広がるスピード(最大
        1.0f,                  // 広がるスピード(最小
        0.5f,                  // 上昇スピード(最大)
        0.5f,                  // 上昇スピード(最小)
        0.6f,                  // 寿命(最大)
        1.2f,                  // 寿命(最小)
        0.05f,                 // 大きさ(最大)
        0.1f,                  // 大きさ(最小)
        EffectShape::Fountain, // 形状リストから選択
        0.1f,                  // 高さのオフセット
        2.0f                   // 散らばり
    };
}

// 1つの光の粒のデータ
struct Particle
{
    DirectX::SimpleMath::Vector3 worldPos;
    float velocityX;
    float velocityY;
    float velocityZ;
    float lifeTime;
    float maxLifeTime;
    float scale;
    DirectX::SimpleMath::Color color;
};

struct ParticleVertex
{
    DirectX::SimpleMath::Vector3 pos;
    float size;
    DirectX::SimpleMath::Color color;
};

class EffectManager
{
    //定数宣言
private:
    static const int MAX_PARTICLES = 1000;

public:
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Update(GameContext& context);
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                const DirectX::XMFLOAT3& cameraPos);

    void PlayEffect(const DirectX::SimpleMath::Vector3& worldPos, const EffectConfig& config,
                    DirectX::SimpleMath::Color color);

private:
    std::unique_ptr<DirectX::CommonStates> m_states;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture;
    std::vector<Particle> m_particles;

    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11GeometryShader> m_geometryShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;

    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_constantBuffer;

    struct GSConstantBuffer
    {
        DirectX::XMMATRIX View;
        DirectX::XMMATRIX Projection;
        DirectX::XMFLOAT3 CameraPos;
        float padding;
    };
};