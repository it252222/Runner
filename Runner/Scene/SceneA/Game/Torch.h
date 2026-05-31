// Torch.h
#pragma once
#include "GameContext.h"
#include <DirectXMath.h>
#include <GeometricPrimitive.h>
#include <Effects.h>
#include <memory>
#include <vector> // 追加

// 炎の1粒を表す構造体（追加）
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

class Torch
{
public:
    Torch();
    void Initialize(GameContext& context);
    void Update(GameContext& context);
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

    // 発光表現（陰影なし）にするためのカスタムエフェクトとレイアウト
    std::unique_ptr<DirectX::BasicEffect> m_effect;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;

    // --- ここから追加 ---
    std::unique_ptr<DirectX::GeometricPrimitive> m_flameShape; // 炎用の平面モデル
    std::vector<FlameParticle> m_particles;                    // 発生した炎のリスト
    float m_emitTimer = 0.0f;                                  // 発生タイミング用タイマー
};