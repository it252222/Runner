#pragma once
#include "GameContext.h"
#include <DirectXMath.h>
#include <GeometricPrimitive.h>
#include <Effects.h>
#include <memory>
#include <vector>

// 炎の1粒を表す構造体
struct FlameParticle
{
    DirectX::XMFLOAT3 position; // 現在地
    DirectX::XMFLOAT3 velocity; // 移動速度
    float angle;                // Z軸の回転角度
    float angleSpeed;           // 回転するスピード
    float life;                 // 残り寿命
    float maxLife;              // 初期寿命
    float scale;                // 大きさ
};

// 松明の光源とパーティクルエフェクトを管理するクラス
class Torch
{
public:
    Torch();

    // 初期化処理
    void Initialize(GameContext& context);

    // 更新処理
    void Update(GameContext& context);

    // 描画処理
    void DrawDebug(DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    void SetPosition(const DirectX::XMFLOAT3& pos)
    {
        m_position = pos;
    }

    DirectX::XMFLOAT3 GetPosition() const;
    DirectX::XMFLOAT3 GetColor() const;
    float GetRange() const;

private:
    DirectX::XMFLOAT3 m_position;
    DirectX::XMFLOAT3 m_color;
    float m_range;
    std::unique_ptr<DirectX::GeometricPrimitive> m_shape;

    std::unique_ptr<DirectX::BasicEffect> m_effect;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;

    std::unique_ptr<DirectX::GeometricPrimitive> m_flameShape;
    std::vector<FlameParticle> m_particles;
    float m_emitTimer = 0.0f;
};