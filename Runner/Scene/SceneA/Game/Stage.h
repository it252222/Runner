#pragma once
#include "GameContext.h"
#include "Wall.h"
#include "Floor.h"
#include <vector>
#include <string>
#include <memory>
#include <DirectXMath.h>

class Stage
{
public:
    Stage();
    void Initialize(GameContext& context);

    // 登録された壁を描画する
    void RenderWalls(GameContext& gameContext, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
                     float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
                     DirectX::CXMMATRIX proj);

    // 登録された床を描画する
    void RenderFloors(Floor* floor, GameContext& gameContext, const DirectX::XMFLOAT3& torchPos,
                      const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    // 当たり判定確認用
    bool CheckWallCollision(const DirectX::BoundingSphere& playerSphere) const;
    bool CheckFloorCollision(const DirectX::BoundingSphere& playerSphere, float& outGroundY) const;

private:
    // ステージのマップデータ
    // '#' = 壁, '.' = 通路
    const std::vector<std::string> m_mazeMap = {
        "###########", 
        "#.........#",
        "#.#######.#",
        "#.#.....#.#",
        "#.#.###.#.#", 
        "#.#...#.#.#", 
        "#.###.#.#.#", 
        "#.....#...#",
        "#########.#", 
        "#.........#", 
        "###########"};

    std::unique_ptr<Wall> m_wallResource;
    std::vector<DirectX::XMFLOAT4X4> m_wallTransforms;
    std::vector<DirectX::XMFLOAT4X4> m_floorTransforms;

    // 当たり判定のリスト
    std::vector<DirectX::BoundingBox> m_wallColliders;
    std::vector<DirectX::BoundingBox> m_floorColliders;
};