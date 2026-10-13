//--------------------------------------------------------------------------------------
// File: GameContext.h
//
// シーンへ渡すゲームコンテキストクラス
//
// Date: 2026.3.3
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#pragma once

#include "../GameEngine/StepTimer.h"
#include "../GameEngine/DeviceResources.h"
#include "ImaseLib/DebugRenderer.h"
#include "ImaseLib/DebugCamera.h"
#include "ImaseLib/GridFloor.h"

#include <Keyboard.h>
#include <Mouse.h>
#include <CommonStates.h>

struct LightBufferData
{
    DirectX::XMFLOAT3 cameraPos;       
    float parallaxScale;               
    DirectX::XMFLOAT3 globalLightDir;  
    float globalLightIntensity;        
    DirectX::XMFLOAT3 globalLightColor;
    float ambientIntensity;            
    DirectX::XMFLOAT3 localLightPos;   
    float localLightRange;             
    DirectX::XMFLOAT3 localLightColor; 
    float localLightIntensity;         
    DirectX::XMFLOAT3 localLightDir;   
    int localLightType;                
    float spotInnerAngle;              
    float spotOuterAngle;              
    DirectX::XMFLOAT2 padding2;        
};

// 各シーンに渡す共通リソースを記述してください
struct GameContext
{
    // ステップタイマー
    DX::StepTimer& timer;

    // デバイスリソース
    DX::DeviceResources& deviceResources;

    //// キーボードステートトラッカー
    // DirectX::Keyboard::KeyboardStateTracker& keyboardTracker;

    //// マウスステートトラッカー
    // DirectX::Mouse::ButtonStateTracker& mouseButtonTracker;

    // コモンステート
    DirectX::CommonStates& commonStates;

    // デバッグ用の描画セット
    Imase::DebugRenderer& debugRenderer;

    LightBufferData currentLightData;

    // オーバーライドカメラ情報
    bool hasOverrideCamera = false;
    DirectX::XMMATRIX overrideView = DirectX::XMMatrixIdentity();
    DirectX::XMMATRIX overrideProj = DirectX::XMMatrixIdentity();
    DirectX::XMFLOAT3 overridePos = {0, 0, 0};
};

