#include "pch.h"
#include <WICTextureLoader.h>
#include <DDSTextureLoader.h>
#include <Effects.h>

#include "ResourceManager.h"

// CMOモデルの読み込み時に安全なファクトリクラス
class SafeCMOEffectFactory : public DirectX::IEffectFactory 
{
    ID3D11Device* m_device; // デバイスへのポインタを保持
public:
    // コンストラクタでデバイスを受け取る
    SafeCMOEffectFactory(ID3D11Device* device) : m_device(device) {}

    // IEffectFactoryのCreateEffectをオーバーライドして、独自のBasicEffectを返す
    std::shared_ptr<DirectX::IEffect> CreateEffect(
        const DirectX::IEffectFactory::EffectInfo& info,
        ID3D11DeviceContext* deviceContext) override
    {
        auto effect = std::make_shared<DirectX::BasicEffect>(m_device);
        effect->EnableDefaultLighting();

        // 棚やドアが本来持っているマテリアル色を復元する
        DirectX::XMVECTOR diffuse = DirectX::XMLoadFloat3(&info.diffuseColor);
        effect->SetDiffuseColor(diffuse);

        // 真っ暗にならないように少し環境光を足す
        effect->SetAmbientLightColor(DirectX::XMVectorSet(0.4f, 0.4f, 0.4f, 1.0f));
        effect->SetAlpha(info.alpha);

        // テクスチャと頂点カラーの設定
        effect->SetTextureEnabled(false);
        effect->SetVertexColorEnabled(info.perVertexColor);

        return effect;
    }

    void CreateTexture(const wchar_t* name, ID3D11DeviceContext* deviceContext, ID3D11ShaderResourceView** textureView) override
    {
        // テクスチャが無いというエラーを完全に防ぐため、何もロードしない
        if (textureView) *textureView = nullptr;
    }
};

ResourceManager& ResourceManager::GetInstance()
{
    static ResourceManager instance;
    return instance;
}

std::shared_ptr<DirectX::Model> ResourceManager::GetModel(ID3D11Device* device, const std::wstring& filePath, DirectX::IEffectFactory& fxFactory)
{
    auto it = m_models.find(filePath);
    if (it != m_models.end()) return it->second;

    auto model = DirectX::Model::CreateFromSDKMESH(
        device, filePath.c_str(), fxFactory, DirectX::ModelLoader_CounterClockwise | DirectX::ModelLoader_IncludeBones);
    if (model)
    {
        std::shared_ptr<DirectX::Model> sharedModel = std::move(model);
        m_models[filePath] = sharedModel;
        return sharedModel;
    }
    return nullptr;
}

std::shared_ptr<DX::AnimationSDKMESH> ResourceManager::GetAnimation(const std::wstring& filePath)
{
    auto it = m_animations.find(filePath);
    if (it != m_animations.end()) return it->second;

    auto animation = std::make_shared<DX::AnimationSDKMESH>();
    if (SUCCEEDED(animation->Load(filePath.c_str())))
    {
        m_animations[filePath] = animation;
        return animation;
    }
    return nullptr;
}

Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> ResourceManager::GetTexture(ID3D11Device* device, const std::wstring& filePath)
{
    auto it = m_textures.find(filePath);
    if (it != m_textures.end()) return it->second;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> texture;
    if (SUCCEEDED(DirectX::CreateWICTextureFromFile(device, filePath.c_str(), nullptr, texture.GetAddressOf())))
    {
        m_textures[filePath] = texture;
        return texture;
    }
    return nullptr;
}

std::shared_ptr<DirectX::Model> ResourceManager::GetModelCMO(ID3D11Device* device, const std::wstring& filePath, DirectX::IEffectFactory& fxFactory)
{
    auto it = m_models.find(filePath);
    if (it != m_models.end()) return it->second;

    try
    {
        // ★例外を吐かせる元凶だった標準ファクトリを捨て、完全遮断版を使う
        SafeCMOEffectFactory safeFactory(device);
        auto model = DirectX::Model::CreateFromCMO(device, filePath.c_str(), safeFactory);
        if (model)
        {
            std::shared_ptr<DirectX::Model> sharedModel(model.release());
            m_models[filePath] = sharedModel;
            return sharedModel;
        }
    }
    catch (const std::exception& e)
    {
        OutputDebugStringA(("Model Load Failed: " + std::string(e.what()) + "\n").c_str());
    }

    return nullptr;
}

Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> ResourceManager::GetTextureDDS(ID3D11Device* device, const std::wstring& filePath)
{
    auto it = m_textures.find(filePath);
    if (it != m_textures.end()) return it->second;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> texture;
    if (SUCCEEDED(DirectX::CreateDDSTextureFromFile(device, filePath.c_str(), nullptr, texture.GetAddressOf())))
    {
        m_textures[filePath] = texture;
        return texture;
    }
    return nullptr;
}

Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> ResourceManager::GetWhiteTexture(ID3D11Device* device)
{
    if (m_whiteTexture) return m_whiteTexture;

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = 1;
    desc.Height = 1;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    uint32_t color = 0xFFFFFFFF;
    D3D11_SUBRESOURCE_DATA initData = { &color, sizeof(uint32_t), 0 };

    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
    if (SUCCEEDED(device->CreateTexture2D(&desc, &initData, tex.GetAddressOf())))
    {
        device->CreateShaderResourceView(tex.Get(), nullptr, m_whiteTexture.GetAddressOf());
    }
    return m_whiteTexture;
}