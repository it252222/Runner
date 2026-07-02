#pragma once
#include "GameContext.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <SimpleMath.h>

class StaminaUI
{
private:
    // ==========================================
    // 構造体定義
    // ==========================================
    struct UIVertex
    {
        DirectX::SimpleMath::Vector3 pos;
        DirectX::SimpleMath::Vector2 tex;
    };

    struct StaminaConstantBuffer
    {
        float ratio;
        int isExhausted; // シェーダー上で真偽を判定するためのフラグ (0 or 1)
        DirectX::SimpleMath::Vector2 padding;
    };

public:
    StaminaUI();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);

    void Update(float ratio, bool isExhausted);

    void Render(GameContext& context);

private:
    // ==========================================
    // 内部変数（描画リソース群）
    // ==========================================
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_constantBuffer;

    float m_currentRatio;
    bool m_isExhausted;
};