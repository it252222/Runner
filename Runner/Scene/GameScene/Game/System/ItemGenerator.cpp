#include "pch.h"
#include "ItemGenerator.h"
#include "GameContext.h"
#include "../LootObject/GoldenBarObject.h"
#include "../LootObject/UtahTeapotObject.h"

std::unique_ptr<GoldenBarObject> ItemGenerator::CreateGoldenBar(GameContext& context, const DirectX::XMFLOAT3& position)
{
    auto item = std::make_unique<GoldenBarObject>();
    item->Initialize(context, position);

    return item;
}

std::unique_ptr<UtahTeapotObject> ItemGenerator::CreateTeapot(GameContext& context, const DirectX::XMFLOAT3& position)
{
    auto item = std::make_unique<UtahTeapotObject>();
    item->Initialize(context, position);
    return item;
}