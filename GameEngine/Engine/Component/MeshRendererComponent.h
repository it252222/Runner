#pragma once
#include "IComponent.h"
#include <string>
#include <memory>
#include <wrl/client.h>
#include "GameContext.h"
#include <Model.h>
#include <nlohmann/json.hpp>

// 3Dモデルを描画するためのコンポーネントクラス
class MeshRendererComponent : public IComponent
{
public:
    // インスペクタに表示するコンポーネントの型名を取得する
    const char* GetTypeName() const override
    {
        return "Mesh Renderer";
    }

    // インスペクタでのUI描画処理
    bool DrawInspector() override;

    // 毎フレーム呼ばれる実際の描画処理
    void Render(GameContext& /*context*/, const DirectX::XMFLOAT3& /*torchPos*/,
                const DirectX::XMFLOAT3& /*torchColor*/, float /*torchRange*/, const DirectX::XMFLOAT3& /*cameraPos*/,
                DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, GameObject* /*owner*/,
                bool /*showHitboxes*/) override;

    /*
     * @brief 外部からモデルファイルとテクスチャファイルを指定して読み込む
     *
     * @param context ゲームコンテキスト
     * @param model モデルファイルのパス
     * @param texture テクスチャファイルのパス
     *
     * @return なし
     */
    void LoadModel(GameContext& /*context*/, const std::string& model, const std::string& texture);

    // JSONから設定をデシリアライズする
    void LoadFromJson(const nlohmann::json& /*j*/) override;
    // 現在の設定をJSONにシリアライズする
    nlohmann::json SaveToJson() const override;

    // ゲームへのインスタンス化完了時に呼ばれ、必要なリソースロードをトリガーする
    void OnInstantiated(GameContext& /*context*/) override;

    // InspectorやJSONでの公開パラメーター
    std::string modelPath;                                   // モデルファイルのパス
    std::string texturePath;                                 // テクスチャファイルのパス
    DirectX::SimpleMath::Vector3 scale = {1.0f, 1.0f, 1.0f}; // 表示スケール

private:
    // ロードされたモデル本体のポインタ
    std::shared_ptr<DirectX::Model> m_model;
    // ロードされたテクスチャのシェーダーリソースビュー
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture;

    // カスタムシェーダーのリソース
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;

    // シェーダーに渡すための変換行列データをまとめた構造体
    struct TransformBufferData
    {
        DirectX::XMMATRIX world, view, projection;
    };

    // シェーダーに渡すためのマテリアルパラメータをまとめた構造体
    struct MaterialBuffer
    {
        float metallic;       // 金属度合い
        float smoothness;     // 滑らかさ
        float lightIntensity; // 光の受容強度
        float padding;        // アライメント用のパディング
    };

    // リソースのロードが必要かどうかを示すフラグ
    bool m_needsLoad = true;
    // リソースのロードが完了しているかを示すフラグ
    bool m_isLoaded = false;
};