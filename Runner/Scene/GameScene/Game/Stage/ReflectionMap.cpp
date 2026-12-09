#include "pch.h"
#include "ReflectionMap.h"

ReflectionMap::ReflectionMap() : m_width(1280), m_height(720)
{
}

/**
 * @brief 反射を描画するためのテクスチャやレンダーターゲットを初期化する
 *
 * @param device リソース生成用のDirect3Dデバイス
 * @param width 生成するテクスチャの横幅
 * @param height 生成するテクスチャの縦幅
 */
void ReflectionMap::Initialize(ID3D11Device* device, UINT width, UINT height)
{
    m_width = width;
    m_height = height;

    // カラーバッファ用テクスチャの作成
    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = m_width;
    texDesc.Height = m_height;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    device->CreateTexture2D(&texDesc, nullptr, m_texture.ReleaseAndGetAddressOf());
    if (m_texture)
    {
        device->CreateRenderTargetView(m_texture.Get(), nullptr, m_rtv.ReleaseAndGetAddressOf());
        device->CreateShaderResourceView(m_texture.Get(), nullptr, m_srv.ReleaseAndGetAddressOf());
    }

    // 深度バッファ用テクスチャの作成
    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = m_width;
    depthDesc.Height = m_height;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthTex;
    device->CreateTexture2D(&depthDesc, nullptr, depthTex.GetAddressOf());
    if (depthTex)
    {
        device->CreateDepthStencilView(depthTex.Get(), nullptr, m_dsv.ReleaseAndGetAddressOf());
    }
}

/**
 * @brief 描画先をメイン画面からこの反射用テクスチャに切り替る
 *
 * @param gameContext ゲーム全体の共有データ
 */
void ReflectionMap::Bind(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    // レンダーターゲットを反射用テクスチャに変更
    ID3D11RenderTargetView* rtv = m_rtv.Get();
    context->OMSetRenderTargets(1, &rtv, m_dsv.Get());

    // ビューポートを反射テクスチャのサイズに合わせる
    D3D11_VIEWPORT vp = {0.0f, 0.0f, static_cast<float>(m_width), static_cast<float>(m_height), 0.0f, 1.0f};
    context->RSSetViewports(1, &vp);

    // バッファのクリア
    const float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    context->ClearRenderTargetView(m_rtv.Get(), clearColor);
    context->ClearDepthStencilView(m_dsv.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
}

/**
 * @brief 描画先をメイン画面に戻す
 *
 * @param gameContext ゲーム全体の共有データ
 */
void ReflectionMap::Unbind(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    // 元のメイン画面用レンダーターゲットと深度バッファを再バインド
    ID3D11RenderTargetView* mainRTV = gameContext.deviceResources.GetRenderTargetView();
    ID3D11DepthStencilView* mainDSV = gameContext.deviceResources.GetDepthStencilView();
    context->OMSetRenderTargets(1, &mainRTV, mainDSV);

    // ビューポートを元の画面サイズに戻す
    auto size = gameContext.deviceResources.GetOutputSize();
    D3D11_VIEWPORT vp = {0.0f, 0.0f, static_cast<float>(size.right), static_cast<float>(size.bottom), 0.0f, 1.0f};
    context->RSSetViewports(1, &vp);
}

/**
 * @brief 描画結果が書き込まれたテクスチャリソースを取得する
 *
 * @return 床などのシェーダーに渡すためのSRV
 */
ID3D11ShaderResourceView* ReflectionMap::GetSRV() const
{
    return m_srv.Get();
}

/**
 * @brief 鏡面世界を描画するための反転カメラ行列を計算する
 *
 * @param mainView 通常のカメラビュー行列
 * @param reflectionHeight 反射面となる床のY座標
 *
 * @return Y軸方向に反転されたカメラビュー行列
 */
DirectX::XMMATRIX ReflectionMap::GetReflectionViewMatrix(DirectX::CXMMATRIX mainView, float reflectionHeight) const
{
    // 指定した高さを軸にして上下反転させる行列を作成し、現在のビュー行列と合成する
    return DirectX::XMMatrixReflect(DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, -reflectionHeight)) * mainView;
}