#include "pch.h"
#include "Floor.h"
#include <d3dcompiler.h>
#include <WICTextureLoader.h>
#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX::SimpleMath;

/**
 * @brief Floorクラスのコンストラクタ。視差マッピングのスケール等の初期値を設定します。
 */
Floor::Floor() : m_parallaxScale(0.03f), m_isCeiling(false)
{
}

/**
 * @brief 床または天井のモデルデータ、シェーダー、テクスチャを初期化します。
 * @param device リソースを生成するためのDirect3Dデバイス
 * @param context 描画命令を発行するためのデバイスコンテキスト
 * @param isCeiling trueの場合は天井モードとして初期化し、反射や水たまりの表現を無効化します。
 */
void Floor::Initialize(ID3D11Device* device, ID3D11DeviceContext* context, bool isCeiling)
{
    context;
    m_isCeiling = isCeiling;

    // 四角形のポリゴンを形成するための頂点データを定義する
    Vertex vertices[] = {
        // 左上の三角形
        {Vector3(-2.0f, 0.0f, 2.0f), Vector2(0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},

        // 右下の三角形
        {Vector3(-2.0f, 0.0f, -2.0f), Vector2(0.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, 2.0f), Vector2(1.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
        {Vector3(2.0f, 0.0f, -2.0f), Vector2(1.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
    };

    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DEFAULT;
    vbd.ByteWidth = sizeof(vertices);
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit = {vertices};
    device->CreateBuffer(&vbd, &vinit, m_vertexBuffer.GetAddressOf());

    // シェーダーに渡すための変換行列やライティング情報の定数バッファを作成する
    D3D11_BUFFER_DESC cbd = {};
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    cbd.ByteWidth = sizeof(TransformConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_transformCB.GetAddressOf());
    cbd.ByteWidth = sizeof(LightConstantBuffer);
    device->CreateBuffer(&cbd, nullptr, m_lightCB.GetAddressOf());

    // 事前コンパイル済みの頂点シェーダーとピクセルシェーダーを読み込んで設定する
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    HRESULT hr = D3DReadFileToBlob(L"Resources/Shaders/ObjectVS.cso", vsBlob.GetAddressOf());
    if (FAILED(hr))
        return;
    device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
                               m_vertexShader.GetAddressOf());

    hr = D3DReadFileToBlob(L"Resources/Shaders/FloorPS.cso", psBlob.GetAddressOf());
    if (FAILED(hr))
        return;
    device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
                              m_pixelShader.GetAddressOf());

    // 頂点データの構造をシェーダーに教えるためのインプットレイアウトを作成する
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    device->CreateInputLayout(layout, ARRAYSIZE(layout), vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                              m_inputLayout.GetAddressOf());

    // 石畳の質感や凹凸を表現する基本的なテクスチャ群を読み込む
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/wall_diffuse.png", nullptr,
                                      m_colorSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/wall_normal.png", nullptr,
                                      m_normalSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/DisplacementMap.png", nullptr,
                                      m_heightSRV.GetAddressOf());
    DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/AmbientOcclusionMap.png", nullptr,
                                      m_aoSRV.GetAddressOf());

    // 床モードとして初期化された場合のみ、水たまり表現と鏡面反射用のキャンバスを構築する
    if (!m_isCeiling)
    {
        DirectX::CreateWICTextureFromFile(device, L"Resources/Textures/puddle_mask (2).png", nullptr,
                                          m_puddleMaskSRV.GetAddressOf());

        UINT width = 1280;
        UINT height = 720;

        D3D11_TEXTURE2D_DESC texDesc = {};
        texDesc.Width = width;
        texDesc.Height = height;
        texDesc.MipLevels = 1;
        texDesc.ArraySize = 1;
        texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        texDesc.SampleDesc.Count = 1;
        texDesc.Usage = D3D11_USAGE_DEFAULT;
        texDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        device->CreateTexture2D(&texDesc, nullptr, m_reflectionTexture.GetAddressOf());
        device->CreateRenderTargetView(m_reflectionTexture.Get(), nullptr, m_reflectionRTV.GetAddressOf());
        device->CreateShaderResourceView(m_reflectionTexture.Get(), nullptr, m_reflectionSRV.GetAddressOf());

        D3D11_TEXTURE2D_DESC depthDesc = {};
        depthDesc.Width = width;
        depthDesc.Height = height;
        depthDesc.MipLevels = 1;
        depthDesc.ArraySize = 1;
        depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        depthDesc.SampleDesc.Count = 1;
        depthDesc.Usage = D3D11_USAGE_DEFAULT;
        depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

        Microsoft::WRL::ComPtr<ID3D11Texture2D> depthTex;
        device->CreateTexture2D(&depthDesc, nullptr, depthTex.GetAddressOf());
        device->CreateDepthStencilView(depthTex.Get(), nullptr, m_reflectionDSV.GetAddressOf());
    }
}

/**
 * @brief 床または天井を3D空間に描画します。
 * @param gameContext ゲーム全体の共有データ
 * @param torchPos 松明のワールド座標
 * @param torchColor 松明の光の色
 * @param torchRange 松明の光が届く範囲
 * @param cameraPos 現在のカメラのワールド座標
 * @param view カメラのビュー行列
 * @param proj カメラのプロジェクション行列
 * @param world オブジェクトのワールド変換行列
 */
void Floor::Render(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                   float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                   DirectX::CXMMATRIX proj, DirectX::CXMMATRIX world)
{
    // 描画に必要なリソースが正しく読み込めているか確認する
    if (!m_vertexBuffer || !m_transformCB || !m_lightCB || !m_colorSRV || !m_normalSRV || !m_heightSRV || !m_aoSRV)
        return;

    // 床モードにもかかわらず反射用リソースが生成されていない場合は描画を中止する
    if (!m_isCeiling && !m_reflectionSRV)
        return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    // 描画するオブジェクトの座標とカメラ情報を定数バッファに書き込む
    D3D11_MAPPED_SUBRESOURCE mappedResource;
    if (SUCCEEDED(context->Map(m_transformCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource)))
    {
        auto cb = reinterpret_cast<TransformConstantBuffer*>(mappedResource.pData);
        DirectX::XMStoreFloat4x4(&cb->world, DirectX::XMMatrixTranspose(world));
        DirectX::XMStoreFloat4x4(&cb->view, DirectX::XMMatrixTranspose(view));
        DirectX::XMStoreFloat4x4(&cb->projection, DirectX::XMMatrixTranspose(proj));
        context->Unmap(m_transformCB.Get(), 0);
    }

    // ライティングに必要な松明の情報や視差マッピング用のカメラ位置を定数バッファに書き込む
    if (SUCCEEDED(context->Map(m_lightCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource)))
    {
        auto cb = reinterpret_cast<LightConstantBuffer*>(mappedResource.pData);
        cb->cameraPos = cameraPos;
        cb->parallaxScale = m_parallaxScale;
        cb->torchPos = torchPos;
        cb->lightRange = torchRange;
        cb->lightColor = torchColor;
        cb->time = static_cast<float>(gameContext.timer.GetTotalSeconds());
        context->Unmap(m_lightCB.Get(), 0);
    }

    // 頂点バッファとインプットレイアウトをパイプラインにセットする
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    context->IASetInputLayout(m_inputLayout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // 深度テストとカリングステートを設定する
    context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);
    context->RSSetState(gameContext.commonStates.CullCounterClockwise());

    // 各種シェーダーと定数バッファを適用する
    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, m_transformCB.GetAddressOf());

    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    context->PSSetConstantBuffers(1, 1, m_lightCB.GetAddressOf());

    // 天井モードの場合は、反射テクスチャと水たまりマスクに空データを渡し、反射表現を無効化する
    ID3D11ShaderResourceView* srvs[] = {m_colorSRV.Get(),
                                        m_normalSRV.Get(),
                                        m_heightSRV.Get(),
                                        m_aoSRV.Get(),
                                        m_isCeiling ? nullptr : m_reflectionSRV.Get(),
                                        m_isCeiling ? nullptr : m_puddleMaskSRV.Get()};
    context->PSSetShaderResources(0, 6, srvs);

    auto sampler = gameContext.commonStates.LinearWrap();
    context->PSSetSamplers(0, 1, &sampler);

    // 設定した内容で描画命令を発行する
    context->Draw(6, 0);
}