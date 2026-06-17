#include "pch.h"
#include "Shelf.h"
#include <Effects.h>
#include <fstream>
#include <vector>
#include <VertexTypes.h>

// コンパイル済みのシェーダーを読み込むための関数
std::vector<char> ReadCsoData(const std::wstring& filename)
{
    // ファイルパスを作成(ごり押し)
    const std::wstring paths[] = {
        filename,
        L"x64/Debug/" + filename,
        L"../x64/Debug/" + filename,
        L"x64/Release/" + filename,
        L"../x64/Release/" + filename,
    };
    // ファイルを読み込む
    for (const auto& path : paths)
    {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (file.is_open())
        {
            auto size = file.tellg();
            std::vector<char> data(size);
            file.seekg(0, std::ios::beg);
            file.read(data.data(), size);
            return data;
        }
    }
    // 見つからない場合は出力ウィンドウにエラーを出す
    OutputDebugStringW((L"エラー: シェーダーが見つかりません -> " + filename + L"\n").c_str());
    return {};
}

Shelf::Shelf()
{
}

void Shelf::Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                       DirectX::SimpleMath::Vector3 rotation)
{
    m_position = position;
    m_rotation = rotation;

    // 当たり判定の設定
    DirectX::XMFLOAT3 center = position;
    center.y += 1.0f;
    DirectX::XMFLOAT3 extents = DirectX::XMFLOAT3(0.8f, 1.0f, 0.3f);
    DirectX::XMVECTOR quat = DirectX::XMQuaternionRotationRollPitchYaw(rotation.x, rotation.y, rotation.z);
    DirectX::XMFLOAT4 orientation;
    DirectX::XMStoreFloat4(&orientation, quat);
    m_collider = DirectX::BoundingOrientedBox(center, extents, orientation);

    // モデルの読み込み
    DirectX::EffectFactory fx(context.deviceResources.GetD3DDevice());
    fx.SetDirectory(L"Resources/Models");
    m_model = DirectX::Model::CreateFromCMO(context.deviceResources.GetD3DDevice(), L"Resources/Models/shelf.cmo", fx);

    auto device = context.deviceResources.GetD3DDevice();

    // 自作シェーダーとバッファの準備
    auto vsData = ReadCsoData(L"ObjectVS.cso");
    if (!vsData.empty())
    {
        device->CreateVertexShader(vsData.data(), vsData.size(), nullptr, m_vertexShader.ReleaseAndGetAddressOf());
    }

    auto psData = ReadCsoData(L"Object.cso");
    if (!psData.empty())
    {
        device->CreatePixelShader(psData.data(), psData.size(), nullptr, m_pixelShader.ReleaseAndGetAddressOf());
    }

    // モデルの頂点構造に合わせたインプットレイアウトを生成する
    if (!vsData.empty() && m_model)
    {
        // シェーダーの要求と、CMOモデルのデータ構造に完璧に一致する設計図を作る
        const D3D11_INPUT_ELEMENT_DESC manualLayout[] = 
        {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0}};

        device->CreateInputLayout(manualLayout,
                                  5,
                                  vsData.data(), 
                                  vsData.size(), 
                                  m_inputLayout.ReleaseAndGetAddressOf());
    }

    // 3つの定数バッファを作成
    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    desc.ByteWidth = sizeof(TransformBufferData);
    device->CreateBuffer(&desc, nullptr, m_transformBuffer.ReleaseAndGetAddressOf());

    desc.ByteWidth = sizeof(LightBufferData);
    device->CreateBuffer(&desc, nullptr, m_lightBuffer.ReleaseAndGetAddressOf());

    desc.ByteWidth = sizeof(MaterialBuffer);
    device->CreateBuffer(&desc, nullptr, m_materialBuffer.ReleaseAndGetAddressOf());
}

void Shelf::Update(GameContext& context)
{
}

void Shelf::Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                   float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                   DirectX::CXMMATRIX proj)
{
    if (m_model)
    {
        auto deviceContext = context.deviceResources.GetD3DDeviceContext();

        // 裏返り対策スケール(-1.0f)込みのワールド行列
        DirectX::SimpleMath::Matrix world =
            DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_rotation.y, m_rotation.x, m_rotation.z) *
            DirectX::SimpleMath::Matrix::CreateTranslation(m_position);

        // 位置情報
        TransformBufferData tb;
        tb.world = DirectX::XMMatrixTranspose(world);
        tb.view = DirectX::XMMatrixTranspose(view);
        tb.projection = DirectX::XMMatrixTranspose(proj);
        deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

        // ライトバッファー
        LightBufferData lb;
        lb.cameraPos = cameraPos;
        lb.parallaxScale = 0.0f;
        lb.torchPos = torchPos;
        lb.lightRange = torchRange;
        lb.lightColor = torchColor;
        lb.time = 0.0f;
        deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &lb, 0, 0);

        // マテリアル要素
        MaterialBuffer mat;
        mat.metallic = 0.0f;   // 金属光沢はゼロ
        mat.smoothness = 0.1f; // ツヤ
        mat.lightIntensity = 2.0f;
        deviceContext->UpdateSubresource(m_materialBuffer.Get(), 0, nullptr, &mat, 0, 0);

        // 描画実行
        m_model->Draw(deviceContext, context.commonStates, world, view, proj, false,
                      [&]()
                      {
                          if (m_vertexShader)
                              deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
                          if (m_pixelShader)
                              deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);
                          if (m_inputLayout)
                              deviceContext->IASetInputLayout(m_inputLayout.Get());

                          ID3D11Buffer* buffers[] = {m_transformBuffer.Get(), m_lightBuffer.Get(),
                                                     m_materialBuffer.Get()};
                          deviceContext->VSSetConstantBuffers(0, 3, buffers);
                          deviceContext->PSSetConstantBuffers(0, 3, buffers);
                      });
    }
}