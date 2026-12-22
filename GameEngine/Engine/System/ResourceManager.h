#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <string>
#include <unordered_map>
#include <memory>
#include <mutex>

#include "Model.h"
#include "Animation.h"
#include "Effects.h"

// リソースを一括管理・共有するシングルトンクラス
class ResourceManager
{
public:
    // インスタンスの取得
    static ResourceManager& GetInstance();

    // モデルの取得
    std::shared_ptr<DirectX::Model> GetModel(ID3D11Device* device, const std::wstring& filePath,
                                             DirectX::IEffectFactory& fxFactory);

    // アニメーションの取得
    std::shared_ptr<DX::AnimationSDKMESH> GetAnimation(const std::wstring& filePath);

    // テクスチャの取得
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> GetTexture(ID3D11Device* device, const std::wstring& filePath);

    // CMOモデルの取得
    std::shared_ptr<DirectX::Model> GetModelCMO(ID3D11Device* device, const std::wstring& filePath,
                                                DirectX::IEffectFactory& fxFactory);

    // DDSテクスチャの取得
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> GetTextureDDS(ID3D11Device* device, const std::wstring& filePath);

    // 真っ白なダミーテクスチャを取得する
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> GetWhiteTexture(ID3D11Device* device);

private:
    // コンストラクタとデストラクタを非公開にしてシングルトンにする
    ResourceManager() = default;
    ~ResourceManager() = default;
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

private:
    std::unordered_map<std::wstring, std::shared_ptr<DirectX::Model>> m_models;                    // CMOモデル
    std::unordered_map<std::wstring, std::shared_ptr<DX::AnimationSDKMESH>> m_animations;          // アニメーション
    std::unordered_map<std::wstring, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> m_textures; // テクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture; // 白いダミーテクスチャ
    mutable std::mutex m_mutex;                                      // キャッシュ操作の排他制御用
};