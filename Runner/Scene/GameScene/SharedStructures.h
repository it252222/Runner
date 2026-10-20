#pragma once
#include <DirectXMath.h>

/**
 * @brief ワールド・ビュー・プロジェクション行列を保持する定数バッファ構造体
 */
struct TransformConstantBuffer
{
    DirectX::XMFLOAT4X4 world;      // ワールド行列
    DirectX::XMFLOAT4X4 view;       // ビュー行列
    DirectX::XMFLOAT4X4 projection; // プロジェクション行列
};

/**
 * @brief ライティング情報を保持する定数バッファ構造体
 */
struct LightConstantBuffer
{
    DirectX::XMFLOAT3 cameraPos;  // カメラ位置
    float parallaxScale;          // 視差マッピングのスケール
    DirectX::XMFLOAT3 torchPos;   // 松明の位置
    float lightRange;             // ライトの照射範囲
    DirectX::XMFLOAT3 lightColor; // ライトの色
    float time;                   // 経過時間
};