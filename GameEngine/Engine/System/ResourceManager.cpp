#include "pch.h"
#include <WICTextureLoader.h>
#include <DDSTextureLoader.h>
#include <Effects.h>

#include "ResourceManager.h"

namespace
{
    // 環境光のデフォルト値
    const DirectX::XMVECTORF32 DEFAULT_AMBIENT_LIGHT = {{{0.4f, 0.4f, 0.4f, 1.0f}}};

    // 白いテクスチャの色データ
    constexpr uint32_t WHITE_TEXTURE_COLOR = 0xFFFFFFFF;

    // テクスチャの幅と高さ
    constexpr UINT DUMMY_TEXTURE_SIZE = 1;
}

/*
 * @brief CMOモデルの読み込み時に使用する安全なファクトリクラス
 */
class SafeCMOEffectFactory : public DirectX::IEffectFactory
{
    // デバイスへのポインタを保持する変数
    ID3D11Device* m_device;

public:
    /*
     * @brief コンストラクタ。デバイスを受け取って保持する。
     *
     * @param device Direct3Dデバイス
     */
    SafeCMOEffectFactory(ID3D11Device* device) : m_device(device)
    {
    }

    /*
     * @brief IEffectFactoryのCreateEffectをオーバーライドし、独自のBasicEffectを生成して返す
     *
     * @param info エフェクトの生成に必要な情報
     * @param deviceContext デバイスコンテキスト
     *
     * @return 生成されたエフェクトの共有ポインタ
     */
    std::shared_ptr<DirectX::IEffect> CreateEffect(const DirectX::IEffectFactory::EffectInfo& info,
                                                   ID3D11DeviceContext* /*deviceContext*/) override
    {
        // デバイスを使ってBasicEffectのインスタンスを生成する
        auto effect = std::make_shared<DirectX::BasicEffect>(m_device);
        // デフォルトのライティングを有効にする
        effect->EnableDefaultLighting();

        // モデル情報からディフューズカラーを読み込む
        DirectX::XMVECTOR diffuse = DirectX::XMLoadFloat3(&info.diffuseColor);
        // エフェクトにディフューズカラーを設定し、色を復元する
        effect->SetDiffuseColor(diffuse);

        // モデルが真っ暗にならないように、少し環境光を足して設定する
        effect->SetAmbientLightColor(DEFAULT_AMBIENT_LIGHT);
        // アルファ値を設定する
        effect->SetAlpha(info.alpha);

        // テクスチャは使用しないように設定する
        effect->SetTextureEnabled(false);
        // 頂点カラーを使用するかどうかのフラグを設定する
        effect->SetVertexColorEnabled(info.perVertexColor);

        // 設定が完了したエフェクトを返す
        return effect;
    }

    /*
     * @brief テクスチャを生成する関数
     *
     * @param name テクスチャファイル名
     * @param deviceContext デバイスコンテキスト
     * @param textureView 生成されたテクスチャビューを格納するポインタ
     *
     * @return なし
     */
    void CreateTexture(const wchar_t* /*name*/, ID3D11DeviceContext* /*deviceContext*/,
                       ID3D11ShaderResourceView** textureView) override
    {
        if (textureView)
        {
            // ダミーの白テクスチャを返す
            auto whiteTex = ResourceManager::GetInstance().GetWhiteTexture(m_device);
            *textureView = whiteTex.Get();

            // 呼び出し元で参照カウントを加算する
            if (*textureView)
            {
                (*textureView)->AddRef();
            }
        }
    }
};

/*
 * @brief ResourceManagerのシングルトンインスタンスを取得する
 *
 * @return ResourceManagerのインスタンスの参照
 */
ResourceManager& ResourceManager::GetInstance()
{
    // 静的ローカル変数としてインスタンスを保持し、初回呼び出し時に生成する
    static ResourceManager instance;
    return instance;
}

/*
 * @brief SDKMESHモデルを取得する
 *
 * @param device Direct3Dデバイス
 * @param filePath モデルファイルのパス
 * @param fxFactory エフェクト生成用のファクトリ
 *
 * @return モデルの共有ポインタ。ロード失敗時はnullptr。
 */
std::shared_ptr<DirectX::Model> ResourceManager::GetModel(ID3D11Device* device, const std::wstring& filePath,
                                                          DirectX::IEffectFactory& fxFactory)
{
    // すでに読み込み済みのモデルがないかキャッシュを検索する
    auto it = m_models.find(filePath);
    // キャッシュに存在する場合はそれをそのまま返す
    if (it != m_models.end())
        return it->second;

    // キャッシュになかった場合は新規にSDKMESHファイルからモデルをロードする
    auto model = DirectX::Model::CreateFromSDKMESH(
        device, filePath.c_str(), fxFactory, DirectX::ModelLoader_CounterClockwise | DirectX::ModelLoader_IncludeBones);

    // ロードに成功した場合
    if (model)
    {
        // unique_ptrからshared_ptrに移動する
        std::shared_ptr<DirectX::Model> sharedModel = std::move(model);
        // キャッシュに保存しておく
        m_models[filePath] = sharedModel;
        // ロードしたモデルを返す
        return sharedModel;
    }

    // ロードに失敗した場合はnullptrを返す
    return nullptr;
}

/*
 * @brief アニメーションデータを取得する
 *
 * @param filePath アニメーションファイルのパス
 *
 * @return アニメーションデータの共有ポインタ。ロード失敗時はnullptr。
 */
std::shared_ptr<DX::AnimationSDKMESH> ResourceManager::GetAnimation(const std::wstring& filePath)
{
    // すでに読み込み済みのアニメーションがないかキャッシュを検索する
    auto it = m_animations.find(filePath);
    // キャッシュに存在する場合はそれを返す
    if (it != m_animations.end())
        return it->second;

    // キャッシュになかった場合は新規にアニメーションインスタンスを生成する
    auto animation = std::make_shared<DX::AnimationSDKMESH>();

    // ファイルからアニメーションデータをロードする
    if (SUCCEEDED(animation->Load(filePath.c_str())))
    {
        // ロードに成功した場合はキャッシュに保存する
        m_animations[filePath] = animation;
        // ロードしたアニメーションを返す
        return animation;
    }

    // ロードに失敗した場合はnullptrを返す
    return nullptr;
}

/*
 * @brief テクスチャを取得する
 *
 * @param device Direct3Dデバイス
 * @param filePath テクスチャファイルのパス
 *
 * @return シェーダーリソースビューのComPtr。ロード失敗時はnullptr。
 */
Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> ResourceManager::GetTexture(ID3D11Device* device,
                                                                             const std::wstring& filePath)
{
    // すでに読み込み済みのテクスチャがないかキャッシュを検索する
    auto it = m_textures.find(filePath);
    // キャッシュに存在する場合はそれを返す
    if (it != m_textures.end())
        return it->second;

    // 拡張子を取得
    std::wstring ext = filePath.substr(filePath.find_last_of(L".") + 1);

    // DDSファイルの場合はGetTextureDDSへ委譲
    if (ext == L"dds")
    {
        return GetTextureDDS(device, filePath);
    }

    // 新規に読み込むためのComPtrを準備
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> texture;
    // ファイルからWICテクスチャ(PNG, JPGなど)をロードする
    if (SUCCEEDED(DirectX::CreateWICTextureFromFile(device, filePath.c_str(), nullptr, texture.GetAddressOf())))
    {
        // ロードに成功した場合はキャッシュに保存する
        m_textures[filePath] = texture;
        // ロードしたテクスチャビューを返す
        return texture;
    }

    // ロードに失敗した場合はnullptrを返す
    return nullptr;
}

/*
 * @brief CMOモデルを取得する
 *
 * @param device Direct3Dデバイス
 * @param filePath CMOモデルファイルのパス
 * @param fxFactory
 *
 * @return モデルの共有ポインタ。ロード失敗時はnullptr。
 */
std::shared_ptr<DirectX::Model> ResourceManager::GetModelCMO(ID3D11Device* device, const std::wstring& filePath,
                                                             DirectX::IEffectFactory& /*fxFactory*/)
{
    // すでに読み込み済みのモデルがないかキャッシュを検索する
    auto it = m_models.find(filePath);
    // キャッシュに存在する場合はそれを返す
    if (it != m_models.end())
        return it->second;

    try
    {
        SafeCMOEffectFactory safeFactory(device);
        // CMOファイルからモデルを生成する
        auto model = DirectX::Model::CreateFromCMO(device, filePath.c_str(), safeFactory);

        // ロードに成功した場合
        if (model)
        {
            // unique_ptrをshared_ptrに移し替える
            std::shared_ptr<DirectX::Model> sharedModel(model.release());
            // キャッシュに保存する
            m_models[filePath] = sharedModel;
            // モデルを返す
            return sharedModel;
        }
    }
    catch (const std::exception& e)
    {
        // 例外が発生した場合はデバッグ出力にエラーメッセージを出す
        OutputDebugStringA(("Model Load Failed: " + std::string(e.what()) + "\n").c_str());
    }

    // ロードに失敗した場合や例外が出た場合はnullptrを返す
    return nullptr;
}

/*
 * @brief DDS形式のテクスチャを取得する
 *
 * @param device Direct3Dデバイス
 * @param filePath DDSファイルのパス
 *
 * @return シェーダーリソースビューのComPtr。ロード失敗時はnullptr。
 */
Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> ResourceManager::GetTextureDDS(ID3D11Device* device,
                                                                                const std::wstring& filePath)
{
    // 読み込み済みのテクスチャがないかキャッシュを検索する
    auto it = m_textures.find(filePath);
    // キャッシュに存在する場合は返す
    if (it != m_textures.end())
        return it->second;

    // ComPtrを準備
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> texture;
    // ファイルからDDSをロードする
    if (SUCCEEDED(DirectX::CreateDDSTextureFromFile(device, filePath.c_str(), nullptr, texture.GetAddressOf())))
    {
        // ロードに成功した場合はキャッシュに保存する
        m_textures[filePath] = texture;
        // ロードしたテクスチャビューを返す
        return texture;
    }

    // ロードに失敗した場合はnullptrを返す
    return nullptr;
}

/*
 * @brief 真っ白なダミーテクスチャを取得する
 *
 * @param device Direct3Dデバイス
 *
 * @return 真っ白なテクスチャのシェーダーリソースビュー
 */
Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> ResourceManager::GetWhiteTexture(ID3D11Device* device)
{
    // ダミーテクスチャが生成されて保持されている場合はそれを返す
    if (m_whiteTexture)
        return m_whiteTexture;

    // テクスチャの作成情報の構造体を初期化する
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = DUMMY_TEXTURE_SIZE;             // 幅
    desc.Height = DUMMY_TEXTURE_SIZE;            // 高さ
    desc.MipLevels = 1;                          // ミップマップ
    desc.ArraySize = 1;                          // 配列サイズ
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;    // フォーマットのRGBA
    desc.SampleDesc.Count = 1;                   // マルチサンプリングはしない
    desc.Usage = D3D11_USAGE_IMMUTABLE;          // 静的なテクスチャとして設定
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE; // シェーダーから読み取るためのフラグを設定

    // 初期化データとして渡す真っ白な色情報を用意する
    uint32_t color = WHITE_TEXTURE_COLOR;
    D3D11_SUBRESOURCE_DATA initData = {&color, sizeof(uint32_t), 0};

    // テクスチャインターフェースを保持する
    Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
    // 設定と初期化データを渡してテクスチャを生成する
    if (SUCCEEDED(device->CreateTexture2D(&desc, &initData, tex.GetAddressOf())))
    {
        // テクスチャの生成に成功したら、それをシェーダーリソースビューを作成し保持する
        device->CreateShaderResourceView(tex.Get(), nullptr, m_whiteTexture.GetAddressOf());
    }

    // 生成したダミーテクスチャを返す
    return m_whiteTexture;
}