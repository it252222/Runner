#pragma once
#include "GameContext.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <SimpleMath.h>

class StaminaUI
{
private:
    // UIポリゴンの1頂点を表す構造体
    struct UIVertex
    {
        DirectX::SimpleMath::Vector3 pos; // 画面上の座標
        DirectX::SimpleMath::Vector2 tex; // テクスチャUV座標
    };

    // シェーダーに毎フレーム渡すスタミナの変動データ
    struct StaminaConstantBuffer
    {
        float ratio;                          // スタミナの残量割合
        int isExhausted;                      // 枯渇ペナルティ中かどうかのフラグ
        DirectX::SimpleMath::Vector2 padding; // パディング
    };

public:
    StaminaUI();

    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Update(float ratio, bool isExhausted);
    void Render(GameContext& context);

private:
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;       // ゲージの形状を保持するバッファ
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader; // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;   // ゲージの色や枠線を計算するピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;   // 頂点データのメモリレイアウト
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_constantBuffer;     // スタミナ残量をシェーダーに渡すための定数バッファ

    // プレイヤーから受け取った現在の状態
    float m_currentRatio; // 現在のスタミナ割合
    bool m_isExhausted;   // スタミナが完全に切れ、回復待ち状態かどうか

    // 定数バッファ転送最適化用キャッシュ
    float m_cachedRatio = -1.0f;
    bool m_cachedExhausted = false;
    bool m_hasCachedCB = false;
};