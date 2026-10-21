#pragma once
#include "GameContext.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <DirectXMath.h>

// 水たまりなどの床反射をレンダリングするためのテクスチャを管理するクラス
class ReflectionMap
{
public:
    ReflectionMap();

    void Initialize(ID3D11Device* device, UINT width = 1280, UINT height = 720);
    void Bind(GameContext& gameContext);
    void Unbind(GameContext& gameContext);
    ID3D11ShaderResourceView* GetSRV() const;
    DirectX::XMMATRIX GetReflectionViewMatrix(DirectX::CXMMATRIX mainView, float reflectionHeight) const;

private:
    // 反射結果を保存する2Dテクスチャとその各種ビュー
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texture;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_rtv;   // 描画先としてのビュー
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srv; // シェーダー参照用としてのビュー
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_dsv;   // 反射描画用の深度バッファ

    // テクスチャの解像度
    UINT m_width;  // 反射テクスチャの横幅ピクセル数
    UINT m_height; // 反射テクスチャの縦幅ピクセル数
};