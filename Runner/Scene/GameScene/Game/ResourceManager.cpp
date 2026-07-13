#include "pch.h"
#include "ResourceManager.h"
#include <WICTextureLoader.h>
#include <DDSTextureLoader.h>

/**
 * @brief ResourceManagerのシングルトンインスタンスを取得します。
 * @return ResourceManagerの参照
 */
ResourceManager& ResourceManager::GetInstance()
{
    static ResourceManager instance;
    return instance;
}

/**
 * @brief 指定されたパスの3Dモデル（SDKMESH）を取得します。既に読み込み済みの場合はメモリ上のキャッシュを返します。
 * @param device D3D11デバイス
 * @param filePath モデルファイルのパス
 * @param fxFactory エフェクトファクトリ
 * @return 共有されたModelのポインタ
 */
std::shared_ptr<DirectX::Model> ResourceManager::GetModel(ID3D11Device* device, const std::wstring& filePath,
                                                          DirectX::IEffectFactory& fxFactory)
{
    auto it = m_models.find(filePath);
    if (it != m_models.end())
    {
        return it->second;
    }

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

/**
 * @brief
 * 指定されたパスのアニメーションデータ（SDKMESH_ANIM）を取得します。既に読み込み済みの場合はキャッシュを返します。
 * @param filePath アニメーションファイルのパス
 * @return 共有されたAnimationSDKMESHのポインタ
 */
std::shared_ptr<DX::AnimationSDKMESH> ResourceManager::GetAnimation(const std::wstring& filePath)
{
    auto it = m_animations.find(filePath);
    if (it != m_animations.end())
    {
        return it->second;
    }

    auto animation = std::make_shared<DX::AnimationSDKMESH>();
    if (SUCCEEDED(animation->Load(filePath.c_str())))
    {
        m_animations[filePath] = animation;
        return animation;
    }
    return nullptr;
}

/**
 * @brief 指定されたパスのテクスチャ（SRV）を取得します。既に読み込み済みの場合はキャッシュを返します。
 * @param device D3D11デバイス
 * @param filePath テクスチャファイルのパス
 * @return テクスチャのシェーダーリソースビュー
 */
Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> ResourceManager::GetTexture(ID3D11Device* device,
                                                                             const std::wstring& filePath)
{
    auto it = m_textures.find(filePath);
    if (it != m_textures.end())
    {
        return it->second;
    }

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> texture;
    if (SUCCEEDED(DirectX::CreateWICTextureFromFile(device, filePath.c_str(), nullptr, texture.GetAddressOf())))
    {
        m_textures[filePath] = texture;
        return texture;
    }
    return nullptr;
}

#include <DDSTextureLoader.h> // ファイル上部に追加してください

/**
 * @brief 指定されたパスのCMOモデルを取得します。既に読み込み済みの場合はキャッシュを返します。
 * @param device D3D11デバイス
 * @param filePath モデルファイルのパス
 * @param fxFactory エフェクトファクトリ
 * @return 共有されたModelのポインタ
 */
std::shared_ptr<DirectX::Model> ResourceManager::GetModelCMO(ID3D11Device* device, const std::wstring& filePath,
                                                             DirectX::IEffectFactory& fxFactory)
{
    auto it = m_models.find(filePath);
    if (it != m_models.end())
        return it->second;

    auto model = DirectX::Model::CreateFromCMO(device, filePath.c_str(), fxFactory);
    if (model)
    {
        std::shared_ptr<DirectX::Model> sharedModel = std::move(model);
        m_models[filePath] = sharedModel;
        return sharedModel;
    }
    return nullptr;
}

/**
 * @brief 指定されたパスのDDSテクスチャを取得します。既に読み込み済みの場合はキャッシュを返します。
 * @param device D3D11デバイス
 * @param filePath テクスチャファイルのパス
 * @return テクスチャのシェーダーリソースビュー
 */
Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> ResourceManager::GetTextureDDS(ID3D11Device* device,
                                                                                const std::wstring& filePath)
{
    auto it = m_textures.find(filePath);
    if (it != m_textures.end())
        return it->second;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> texture;
    if (SUCCEEDED(DirectX::CreateDDSTextureFromFile(device, filePath.c_str(), nullptr, texture.GetAddressOf())))
    {
        m_textures[filePath] = texture;
        return texture;
    }
    return nullptr;
}