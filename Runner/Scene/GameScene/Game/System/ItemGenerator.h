#pragma once
#include <memory>
#include <string>
#include <DirectXMath.h>

struct GameContext;
class GameObject;

// アイテムオブジェクトの生成を担うファクトリークラス
class ItemGenerator
{
public:
    static constexpr const char* PREFAB_NAME_GOLDEN_BAR = "GoldenBar";
    static constexpr const char* PREFAB_NAME_TEAPOT = "Teapot";
    static constexpr const char* PREFAB_NAME_FUSE = "Fuse";

    // プレハブ名を指定してアイテムを生成する
    static std::unique_ptr<GameObject> CreateItem(GameContext& context, const std::string& prefabName, const DirectX::XMFLOAT3& position);

    // 金塊の生成
    static std::unique_ptr<GameObject> CreateGoldenBar(GameContext& context, const DirectX::XMFLOAT3& position);

    // ティーポットの生成
    static std::unique_ptr<GameObject> CreateTeapot(GameContext& context, const DirectX::XMFLOAT3& position);

    // ヒューズ（Fuse）の生成
    static std::unique_ptr<GameObject> CreateFuse(GameContext& context, const DirectX::XMFLOAT3& position);
};