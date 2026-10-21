#pragma once
#include "pch.h"
#include "GameContext.h"
#include <SimpleMath.h>
#include <CommonStates.h>
#include <DirectXColors.h>
#include <wrl/client.h>
#include <vector>

// エフェクトの発生形状を示す列挙型
enum class EffectShape
{
    Ring,    // 輪っか状に均等に広がる
    Sphere,  // 全方位にランダムに弾ける
    Fountain // 噴水のように上方向へ吹き出す
};

// パーティクルエフェクトの挙動パラメータを定義する設定構造体
struct EffectConfig
{
    int numParticles;         // 一度に発生させるパーティクル数
    float speedMin, speedMax; // 広がる水平スピードの最小・最大値
    float velYMin, velYMax;   // 上昇スピードの最小・最大値
    float lifeMin, lifeMax;   // パーティクルの寿命の最小・最大値
    float scaleMin, scaleMax; // パーティクルの大きさの最小・最大値
    EffectShape shape;        // エフェクトの発生形状
    float offsetY;            // 発生源からの高さのオフセットズレ
    float spread = 1.0f;      // 散らばりの幅
};

// よく使われるエフェクト設定のプリミティブ集
namespace EffectPresets
{
    extern const EffectConfig Ring;
    extern const EffectConfig Sparkle;
    extern const EffectConfig Splash;
    extern const EffectConfig Fountain;
}

// 1粒のパーティクルが持つ物理・ライフサイクル情報
struct Particle
{
    DirectX::SimpleMath::Vector3 worldPos; // 3D空間上の現在座標
    float velocityX;                       // X軸方向の速度
    float velocityY;                       // Y軸方向の速度
    float velocityZ;                       // Z軸方向の速度
    float lifeTime;                        // 残り寿命
    float maxLifeTime;                     // 最大寿命
    float scale;                           // パーティクルの大きさ
    DirectX::SimpleMath::Color color;      // パーティクルのカラー
};

// 頂点シェーダーへ送る頂点データ構造体
struct ParticleVertex
{
    DirectX::SimpleMath::Vector3 pos; // ワールド位置
    float size;                       // パーティクルサイズ
    DirectX::SimpleMath::Color color; // 頂点カラー
};

// 粒子エフェクトの生成、更新、およびジオメトリシェーダーを用いた描画を管理するクラス
class EffectManager
{
private:
    static const int MAX_PARTICLES = 1000; // 同時に存在できる最大パーティクル数

public:
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Update(GameContext& context);
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj,
                const DirectX::XMFLOAT3& cameraPos);

    void PlayEffect(const DirectX::SimpleMath::Vector3& worldPos, const EffectConfig& config,
                    DirectX::SimpleMath::Color color);

private:
    // 描画ステート・テクスチャリソース
    std::unique_ptr<DirectX::CommonStates> m_states;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture; // パーティクル用テクスチャ
    std::vector<Particle> m_particles;                          // アクティブなパーティクルのリスト

    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11GeometryShader> m_geometryShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;

    // バッファリソース
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;   // 動的頂点バッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_constantBuffer; // ジオメトリシェーダー用定数バッファ

    // ジオメトリシェーダー用の定数バッファデータ構造体
    struct GSConstantBuffer
    {
        DirectX::XMMATRIX View;
        DirectX::XMMATRIX Projection;
        DirectX::XMFLOAT3 CameraPos;
        float padding;
    };
};