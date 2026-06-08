#include "pch.h"
#include "Shelf.h"

Shelf::Shelf()
{
}

void Shelf::Initialize(GameContext& context, DirectX::SimpleMath::Vector3 position,
                       DirectX::SimpleMath::Vector3 rotation)
{
    DirectX::EffectFactory fx(context.deviceResources.GetD3DDevice());

    m_model = DirectX::Model::CreateFromCMO(context.deviceResources.GetD3DDevice(), L"Resources/Models/shelf.cmo", fx);

}

void Shelf::Update(GameContext& context)
{
    // 棚は特に動かないので、ここでは何もしない
}

void Shelf::Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    if (m_model)
    {
        // 棚の位置を設定
        DirectX::SimpleMath::Matrix world = DirectX::SimpleMath::Matrix::CreateTranslation(0.0f, 0.0f, 0.0f);
        m_model->Draw(context.deviceResources.GetD3DDeviceContext(), context.commonStates, world, view, proj);
    }
}