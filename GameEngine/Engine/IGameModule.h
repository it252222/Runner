#pragma once
#include <d3d11_1.h>

// エンジンとゲームを繋ぐ橋渡しとなるインターフェース
class IGameModule
{
public:
    virtual ~IGameModule() = default;

    // エンジンのリソースを受け取って初期化する
    virtual void Initialize(ID3D11Device* device, ID3D11DeviceContext* context) = 0;

    // 毎フレームのロジック更新
    virtual void Update(float deltaTime) = 0;

    // 描画処理
    virtual void Render(ID3D11DeviceContext* context) = 0;

    // 終了時の解放処理
    virtual void Shutdown() = 0;
};