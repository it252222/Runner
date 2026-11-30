#pragma once

#include "../GameEngine/StepTimer.h"
#include "../GameEngine/DeviceResources.h"
#include "ImaseLib/DebugRenderer.h"
#include "ImaseLib/DebugCamera.h"
#include "ImaseLib/GridFloor.h"

#include <Keyboard.h>
#include <Mouse.h>
#include <CommonStates.h>
#include <SimpleMath.h>

static constexpr int MAX_LIGHTS = 8;

// 1つのローカルライトのデータ
struct LocalLightData
{
    DirectX::XMFLOAT3 pos;     // 位置
    float range;               // 影響範囲
    DirectX::XMFLOAT3 color;   // ライトカラー
    float intensity;           // 強度
    DirectX::XMFLOAT3 dir;     // 照射方向
    int type;                  // ライトタイプ
    float innerAngle;          // 内部照射角
    float outerAngle;          // 外部照射角
    DirectX::XMFLOAT2 padding; // パディング
};

// 定数バッファに送る全体のライトデータ
struct LightBufferData
{
    DirectX::XMFLOAT3 cameraPos; // カメラ位置
    float parallaxScale;         // パララックススケール

    DirectX::XMFLOAT3 globalLightDir;   // 全体ライト方向
    float globalLightIntensity;         // 全体ライト強度
    DirectX::XMFLOAT3 globalLightColor; // 全体ライトカラー
    float ambientIntensity;             // 環境光強度

    int activeLightCount;      // 有効ライト数
    DirectX::XMFLOAT3 padding; // パディング

    LocalLightData localLights[MAX_LIGHTS]; // ローカルライト配列

    DirectX::XMFLOAT3 fogColor;   // 霧の色
    float fogStart;               // 霧の開始距離
    float fogEnd;                 // 霧の終了距離
    int fogEnabled;               // 霧の有効フラグ
    DirectX::XMFLOAT2 fogPadding; // パディング
};

// 各シーンの共通リソース
struct GameContext
{
    DX::StepTimer& timer;                 // ステップタイマー
    DX::DeviceResources& deviceResources; // デバイスリソース
    DirectX::CommonStates& commonStates;  // コモンステート
    Imase::DebugRenderer& debugRenderer;  // デバッグ描画セット

    LightBufferData currentLightData; // 現在のライトデータ

    bool hasOverrideCamera = false;                               // カメラ上書き有効フラグ
    DirectX::XMMATRIX overrideView = DirectX::XMMatrixIdentity(); // 上書きビュー行列
    DirectX::XMMATRIX overrideProj = DirectX::XMMatrixIdentity(); // 上書きプロジェクション行列
    DirectX::XMFLOAT3 overridePos = {0, 0, 0};                    // 上書きカメラ位置

    // Fog設定
    bool fogEnabled = true;
    DirectX::SimpleMath::Color fogColor = DirectX::SimpleMath::Color(0.0f, 0.0f, 0.0f, 1.0f);
    float fogStart = 0.0f;
    float fogEnd = 32.0f;
};