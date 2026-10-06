#pragma once
#include "IComponent.h"
#include <string>
#include <memory>
#include <wrl/client.h>
#include "GameContext.h"
#include <Model.h>
#include <nlohmann/json.hpp>

class MeshRendererComponent : public IComponent
{
public:
    const char* GetTypeName() const override { return "Mesh Renderer"; }

    bool DrawInspector() override;
    void Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
        float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
        DirectX::CXMMATRIX proj, GameObject* owner, bool showHitboxes) override;

    // ロード処理
    void LoadModel(GameContext& context, const std::string& model, const std::string& texture);

    // Prefab用データ管理
    void LoadFromJson(const nlohmann::json& j) override;
    nlohmann::json SaveToJson() const override;

    // LoadFromJsonではパスを覚えるだけなので、実際のGPUリソース読込をここで行う
    void OnInstantiated(GameContext& context) override;

    // Inspector用パラメーター
    std::string modelPath;
    std::string texturePath;
    DirectX::SimpleMath::Vector3 scale = { 1.0f, 1.0f, 1.0f };

private:
    std::shared_ptr<DirectX::Model> m_model;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture;

    // シェーダー関連
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;

    struct TransformBufferData { DirectX::XMMATRIX world, view, projection; };
    struct LightBufferData { DirectX::XMFLOAT3 cameraPos; float parallaxScale; DirectX::XMFLOAT3 torchPos; float lightRange; DirectX::XMFLOAT3 lightColor; float time; };
    struct MaterialBuffer { float metallic; float smoothness; float lightIntensity; float padding; };

    bool m_isLoaded = false;
    bool m_needsLoad = false;
};