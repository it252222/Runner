#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <memory>
#include <vector>
#include <Model.h>
#include <Effects.h>
#include <CommonStates.h>
#include <PrimitiveBatch.h>
#include <VertexTypes.h>
#include <DirectXColors.h>
#include <wrl/client.h>

#include "Animation.h" // DX::AnimationSDKMESH用

class SdkmeshTest
{
public:
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Update(float dt);
    void Render(ID3D11DeviceContext* context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

private:
    // モデルとアニメーション
    std::unique_ptr<DirectX::Model> m_model;
    std::unique_ptr<DX::AnimationSDKMESH> m_animation;

    // 行列バッファ
    std::vector<DirectX::XMMATRIX> m_localBones;
    std::vector<DirectX::XMMATRIX> m_absoluteBones;
    std::vector<DirectX::XMMATRIX> m_skinBones;

    // デバッグ描画（骨格の線を描画するための機能）
    std::unique_ptr<DirectX::CommonStates> m_states;
    std::unique_ptr<DirectX::BasicEffect> m_debugEffect;
    std::unique_ptr<DirectX::PrimitiveBatch<DirectX::VertexPositionColor>> m_batch;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_debugInputLayout;
};