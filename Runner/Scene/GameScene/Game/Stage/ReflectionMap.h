#pragma once
#include "GameContext.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <DirectXMath.h>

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
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texture;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_rtv;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srv;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_dsv;

    UINT m_width;
    UINT m_height;
};