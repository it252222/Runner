#include "pch.h"
#include "MeshRendererComponent.h"
#include "GameObject.h"
#include "ImGui/imgui.h"
#include <d3dcompiler.h>
#pragma comment(lib, "d3dcompiler.lib")

#include <windows.h>
#include "Engine/System/ResourceManager.h" 

inline std::wstring ToWString(const std::string& str)
{
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

bool MeshRendererComponent::DrawInspector()
{
    bool changed = false;

    changed |= ImGui::DragFloat3("Scale", &scale.x, 0.05f);

    char modelBuf[256];
    strcpy_s(modelBuf, sizeof(modelBuf), modelPath.c_str());
    if (ImGui::InputText("Model Path", modelBuf, sizeof(modelBuf)))
    {
        modelPath = modelBuf;
        changed = true;
    }

    char texBuf[256];
    strcpy_s(texBuf, sizeof(texBuf), texturePath.c_str());
    if (ImGui::InputText("Texture Path", texBuf, sizeof(texBuf)))
    {
        texturePath = texBuf;
        changed = true;
    }

    if (ImGui::Button("Apply Model (Requires Reload)"))
    {
        m_needsLoad = true;
    }

    return changed;
}

void MeshRendererComponent::LoadModel(GameContext& context, const std::string& model, const std::string& texture)
{
    modelPath = model;
    texturePath = texture;
    m_isLoaded = false;

    auto device = context.deviceResources.GetD3DDevice();
    DirectX::EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    std::wstring wModelPath = ToWString(modelPath);
    std::wstring wTexPath = ToWString(texturePath);

    auto& rm = ResourceManager::GetInstance();

    bool isCMO = (modelPath.find(".cmo") != std::string::npos);
    if (isCMO)
    {
        m_model = rm.GetModelCMO(device, wModelPath.c_str(), fx);
    }
    else
    {
        m_model = rm.GetModel(device, wModelPath.c_str(), fx);
    }

    m_texture.Reset();
    if (!texturePath.empty())
    {
        if (texturePath.find(".dds") != std::string::npos)
            m_texture = rm.GetTextureDDS(device, wTexPath.c_str());
        else
            m_texture = rm.GetTexture(device, wTexPath.c_str());
    }

    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob, psBlob;
    HRESULT hrVS = D3DReadFileToBlob(L"Resources/Shaders/ObjectVS.cso", vsBlob.GetAddressOf());
    if (SUCCEEDED(hrVS))
        device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr,
            m_vertexShader.ReleaseAndGetAddressOf());

    HRESULT hrPS = D3DReadFileToBlob(L"Resources/Shaders/ObjectPS.cso", psBlob.GetAddressOf());
    if (SUCCEEDED(hrPS))
        device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr,
            m_pixelShader.ReleaseAndGetAddressOf());

    if (SUCCEEDED(hrVS) && m_model)
    {
        const D3D11_INPUT_ELEMENT_DESC manualLayout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0} };
        device->CreateInputLayout(manualLayout, 5, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
            m_inputLayout.ReleaseAndGetAddressOf());
    }

    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.ByteWidth = sizeof(TransformBufferData);
    device->CreateBuffer(&desc, nullptr, m_transformBuffer.ReleaseAndGetAddressOf());
    desc.ByteWidth = sizeof(LightBufferData);
    device->CreateBuffer(&desc, nullptr, m_lightBuffer.ReleaseAndGetAddressOf());
    desc.ByteWidth = sizeof(MaterialBuffer);
    device->CreateBuffer(&desc, nullptr, m_materialBuffer.ReleaseAndGetAddressOf());

    m_isLoaded = true;
}

void MeshRendererComponent::Render(GameContext& context, const DirectX::XMFLOAT3& torchPos, const DirectX::XMFLOAT3& torchColor,
    float torchRange, const DirectX::XMFLOAT3& cameraPos, DirectX::CXMMATRIX view,
    DirectX::CXMMATRIX proj, GameObject* owner, bool showHitboxes)
{
    if (m_needsLoad)
    {
        LoadModel(context, modelPath, texturePath);
        m_needsLoad = false;
    }

    if (!m_isLoaded || !m_model || !owner)
        return;

    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    DirectX::SimpleMath::Vector3 pos = owner->GetPosition();
    DirectX::SimpleMath::Vector3 rot = owner->GetRotation();

    auto scaleMat = DirectX::SimpleMath::Matrix::CreateScale(scale);
    auto rotMat = DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(rot.y, rot.x, rot.z);
    auto posMat = DirectX::SimpleMath::Matrix::CreateTranslation(pos);
    DirectX::SimpleMath::Matrix world = scaleMat * rotMat * posMat;

    bool isCMO = (modelPath.find(".cmo") != std::string::npos);
    bool hasTexture = !texturePath.empty();

    if (isCMO && !hasTexture)
    {
        // ★テクスチャのない棚は、マテリアル色を引き継いだ上で透けを防止して描画！
        m_model->Draw(deviceContext, context.commonStates, world, view, proj, false, [&]()
            {
                deviceContext->RSSetState(context.commonStates.CullNone());
            });
    }
    else
    {
        // ★テクスチャのある金塊などはカスタムシェーダーで描画！
        TransformBufferData tb;
        tb.world = DirectX::XMMatrixTranspose(world);
        tb.view = DirectX::XMMatrixTranspose(view);
        tb.projection = DirectX::XMMatrixTranspose(proj);
        deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

        LightBufferData lb;
        lb.cameraPos = cameraPos;
        lb.parallaxScale = 0.0f;
        lb.torchPos = torchPos;
        lb.lightRange = torchRange;
        lb.lightColor = torchColor;
        lb.time = 0.0f;
        deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &lb, 0, 0);

        MaterialBuffer mat;
        mat.metallic = 0.4f;
        mat.smoothness = 0.3f;
        mat.lightIntensity = 10.0f;
        deviceContext->UpdateSubresource(m_materialBuffer.Get(), 0, nullptr, &mat, 0, 0);

        m_model->Draw(deviceContext, context.commonStates, world, view, proj, false,
            [&]()
            {
                deviceContext->RSSetState(context.commonStates.CullNone()); // 透け防止

                auto& rm = ResourceManager::GetInstance();
                ID3D11ShaderResourceView* texToUse = m_texture ? m_texture.Get() : rm.GetWhiteTexture(context.deviceResources.GetD3DDevice()).Get();
                deviceContext->PSSetShaderResources(0, 1, &texToUse);

                auto sampler = context.commonStates.LinearWrap();
                deviceContext->PSSetSamplers(0, 1, &sampler);

                if (m_vertexShader) deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
                if (m_pixelShader) deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);
                if (m_inputLayout) deviceContext->IASetInputLayout(m_inputLayout.Get());

                ID3D11Buffer* buffers[] = { m_transformBuffer.Get(), m_lightBuffer.Get(), m_materialBuffer.Get() };
                deviceContext->VSSetConstantBuffers(0, 3, buffers);
                deviceContext->PSSetConstantBuffers(0, 3, buffers);
            });
    }
}

nlohmann::json MeshRendererComponent::SaveToJson() const
{
    nlohmann::json j;
    j["type"] = GetTypeName();
    j["modelPath"] = modelPath;
    j["texturePath"] = texturePath;
    j["scale"] = { scale.x, scale.y, scale.z };
    return j;
}

void MeshRendererComponent::LoadFromJson(const nlohmann::json& j)
{
    modelPath = j.value("modelPath", "");
    texturePath = j.value("texturePath", "");
    if (j.contains("scale") && j["scale"].is_array() && j["scale"].size() == 3)
    {
        scale = DirectX::SimpleMath::Vector3(j["scale"][0], j["scale"][1], j["scale"][2]);
    }
}

void MeshRendererComponent::OnInstantiated(GameContext& context)
{
    if (!modelPath.empty())
    {
        LoadModel(context, modelPath, texturePath);
    }
}