#include "pch.h"
#include "Stage.h"

using namespace DirectX;

Stage::Stage()
{
}

void Stage::Initialize(GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // 壁の描画リソースを初期化
    m_wallResource = std::make_unique<Wall>();
    m_wallResource->Initialize(device, deviceContext);

    // ★ ここで壁の配置（行列）を設定してステージを作る！
    // 例：正面の壁
    XMFLOAT4X4 wall1;
    XMMATRIX rot1 = XMMatrixRotationY(XMConvertToRadians(0.0f));
    XMMATRIX trans1= XMMatrixTranslation(0.0f, 0.0f, 2.0f);
    XMStoreFloat4x4(&wall1, rot1 * trans1);
    m_wallTransforms.push_back(wall1);

    // 例：右側の壁 (X軸に移動させ、Y軸で-90度回転)
    XMFLOAT4X4 wall2;
    XMMATRIX rot2 = XMMatrixRotationY(XMConvertToRadians(90.0f));
    XMMATRIX trans2 = XMMatrixTranslation(2.0f, 0.0f, 0.0f);
    XMStoreFloat4x4(&wall2, rot2 * trans2);
    m_wallTransforms.push_back(wall2);

    // 例：左側の壁 (X軸に移動させ、Y軸で90度回転)
    XMFLOAT4X4 wall3;
    XMMATRIX rot3 = XMMatrixRotationY(XMConvertToRadians(-90.0f));
    XMMATRIX trans3 = XMMatrixTranslation(-2.0f, 0.0f, 0.0f);
    XMStoreFloat4x4(&wall3, rot3 * trans3);
    m_wallTransforms.push_back(wall3);
}

void Stage::Render(GameContext& gameContext, const XMFLOAT3& torchPos, const XMFLOAT3& torchColor, float torchRange,
                   const XMFLOAT3& cameraPos, CXMMATRIX view, CXMMATRIX proj)
{
    // 配置されている壁の数だけ、場所を変えながら描画を繰り返す
    for (const auto& transform : m_wallTransforms)
    {
        XMMATRIX world = XMLoadFloat4x4(&transform);
        m_wallResource->Render(gameContext, torchPos, torchColor, torchRange, cameraPos, view, proj, world);
    }
}