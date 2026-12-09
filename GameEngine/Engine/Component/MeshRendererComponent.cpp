#include "pch.h"
#include "MeshRendererComponent.h"
#include "GameObject.h"
#include "ImGui/imgui.h"
#include <d3dcompiler.h>
#include <Effects.h>
#pragma comment(lib, "d3dcompiler.lib")

#include <windows.h>
#include "Engine/System/ResourceManager.h"

namespace
{
    // 文字列バッファの最大長
    constexpr size_t MAX_PATH_BUFFER_SIZE = 256;

    // スライダーのステップ幅
    constexpr float SCALE_DRAG_STEP = 0.05f;

    // シェーダーファイルのパス
    const wchar_t* VS_SHADER_PATH = L"Resources/Shaders/ObjectVS.cso";
    const wchar_t* PS_SHADER_PATH = L"Resources/Shaders/ObjectPS.cso";

    // モデルディレクトリのデフォルトパス
    const wchar_t* MODEL_DIRECTORY = L"Resources/Models";

    // マテリアルのデフォルト値
    constexpr float DEFAULT_METALLIC = 0.4f;
    constexpr float DEFAULT_SMOOTHNESS = 0.3f;
    constexpr float DEFAULT_LIGHT_INTENSITY = 1.0f;
}

/*
 * @brief stringをwstringに変換するヘルパー関数
 *
 * @param str 変換元のstring
 *
 * @return 変換後のwstring
 */
static inline std::wstring ToWString(const std::string& str)
{
    // 空文字の場合は空のワイド文字列を返す
    if (str.empty())
        return std::wstring();

    // 変換後のワイド文字列の長さを取得する
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);
    // 必要な長さでバッファを確保
    std::wstring wstrTo(size_needed, 0);
    // 実際に変換してバッファに書き込む
    MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), wstrTo.data(), size_needed);

    return wstrTo;
}

/*
 * @brief インスペクタにメッシュレンダラーの設定を描画する
 *
 * @return パラメータが変更された場合はtrue
 */
bool MeshRendererComponent::DrawInspector()
{
    bool changed = false;

    // スケールを調整するドラッグUI
    changed |= ImGui::DragFloat3("Scale", &scale.x, SCALE_DRAG_STEP);

    // モデルファイルパスを入力するテキストボックス
    char modelBuf[MAX_PATH_BUFFER_SIZE];
    strcpy_s(modelBuf, sizeof(modelBuf), modelPath.c_str());
    if (ImGui::InputText("Model Path", modelBuf, sizeof(modelBuf)))
    {
        modelPath = modelBuf;
        changed = true;
    }

    // テクスチャファイルパスを入力するテキストボックス
    char texBuf[MAX_PATH_BUFFER_SIZE];
    strcpy_s(texBuf, sizeof(texBuf), texturePath.c_str());
    if (ImGui::InputText("Texture Path", texBuf, sizeof(texBuf)))
    {
        texturePath = texBuf;
        changed = true;
    }

    // 文字列を変更しただけではロードされないため、明示的に再ロードを促すボタンを配置
    if (ImGui::Button("Apply Model (Requires Reload)"))
    {
        // フラグを立てて、次回のRender呼び出し時にロード処理を走らせる
        m_needsLoad = true;
    }

    return changed;
}

/*
 * @brief モデルとテクスチャ、シェーダーなどのリソースをメモリにロードする
 *
 * @param context ゲームコンテキスト
 * @param model モデルファイルのパス
 * @param texture テクスチャファイルのパス
 *
 * @return なし
 */
void MeshRendererComponent::LoadModel(GameContext& context, const std::string& model, const std::string& texture)
{
    // パスをコンポーネントに保存し、ロード状態を未完了にリセット
    modelPath = model;
    texturePath = texture;
    m_isLoaded = false;

    // パスが空の場合はロードを行わず、フラグだけをリセットして終了
    if (modelPath.empty())
    {
        m_needsLoad = false;
        return;
    }

    // デバイスを取得
    auto device = context.deviceResources.GetD3DDevice();

    // エフェクトファクトリを作成し、テクスチャ検索ディレクトリを設定
    DirectX::EffectFactory fx(device);
    fx.SetDirectory(MODEL_DIRECTORY);

    // パス文字列をwstringに変換
    std::wstring wModelPath = ToWString(modelPath);
    std::wstring wTexPath = ToWString(texturePath);

    // リソースマネージャーのシングルトンを取得
    auto& rm = ResourceManager::GetInstance();

    // 拡張子がCMOファイルかどうかを判定
    bool isCMO = (modelPath.find(".cmo") != std::string::npos);
    if (isCMO)
    {
        // CMO用の専用読み込み関数を使ってモデルを取得
        m_model = rm.GetModelCMO(device, wModelPath.c_str(), fx);
    }
    else
    {
        // 一般的なモデルを取得
        m_model = rm.GetModel(device, wModelPath.c_str(), fx);
    }

    // 以前のテクスチャを解放
    m_texture.Reset();
    // テクスチャパスが指定されている場合
    if (!texturePath.empty())
    {
        // DDSかどうかを判定して読み込み先を分ける
        if (texturePath.find(".dds") != std::string::npos)
        {
            m_texture = rm.GetTextureDDS(device, wTexPath.c_str());
        }
        else
        {
            m_texture = rm.GetTexture(device, wTexPath.c_str());
        }
    }

    // カスタムシェーダーを使用するか判定（テクスチャなしCMO以外はカスタムシェーダー使用）
    m_useCustomShader = (!isCMO || !texturePath.empty());

    if (m_useCustomShader)
    {
        // カスタムシェーダーの読み込み用オブジェクト（バイトコードはキャッシュして再利用）
        static Microsoft::WRL::ComPtr<ID3DBlob> s_vsBlob, s_psBlob;

        if (!s_vsBlob)
        {
            D3DReadFileToBlob(VS_SHADER_PATH, s_vsBlob.GetAddressOf());
        }
        if (!s_psBlob)
        {
            D3DReadFileToBlob(PS_SHADER_PATH, s_psBlob.GetAddressOf());
        }

        // 頂点シェーダーの作成
        if (s_vsBlob && !m_vertexShader)
        {
            device->CreateVertexShader(s_vsBlob->GetBufferPointer(), s_vsBlob->GetBufferSize(), nullptr,
                                       m_vertexShader.GetAddressOf());
        }

        // ピクセルシェーダーの作成
        if (s_psBlob && !m_pixelShader)
        {
            device->CreatePixelShader(s_psBlob->GetBufferPointer(), s_psBlob->GetBufferSize(), nullptr,
                                      m_pixelShader.GetAddressOf());
        }

        // シェーダーとモデルが正常に存在する場合、頂点のレイアウトを作成する
        if (s_vsBlob && m_model && !m_inputLayout)
        {
            // シェーダーが期待する頂点データの配列構成を定義
            const D3D11_INPUT_ELEMENT_DESC manualLayout[] = {
                {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
                 D3D11_INPUT_PER_VERTEX_DATA, 0},
                {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
                 0},
                {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
                 D3D11_INPUT_PER_VERTEX_DATA, 0},
                {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
                 0},
                {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA,
                 0}};

            // デバイスにインプットレイアウトを作成
            device->CreateInputLayout(manualLayout, 5, s_vsBlob->GetBufferPointer(), s_vsBlob->GetBufferSize(),
                                      m_inputLayout.GetAddressOf());
        }

        // シェーダーに値を送るための定数バッファを作成
        D3D11_BUFFER_DESC desc = {};
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

        // トランスフォーム用バッファ
        if (!m_transformBuffer)
        {
            desc.ByteWidth = sizeof(TransformBufferData);
            device->CreateBuffer(&desc, nullptr, m_transformBuffer.GetAddressOf());
        }

        // ライト用バッファ
        if (!m_lightBuffer)
        {
            desc.ByteWidth = sizeof(LightBufferData);
            device->CreateBuffer(&desc, nullptr, m_lightBuffer.GetAddressOf());
        }

        // マテリアル用バッファ（固定値のため生成時に初期データを転送）
        if (!m_materialBuffer)
        {
            MaterialBuffer mat = {};
            mat.metallic = DEFAULT_METALLIC;
            mat.smoothness = DEFAULT_SMOOTHNESS;
            mat.lightIntensity = DEFAULT_LIGHT_INTENSITY;

            D3D11_SUBRESOURCE_DATA initData = {};
            initData.pSysMem = &mat;

            desc.ByteWidth = sizeof(MaterialBuffer);
            device->CreateBuffer(&desc, &initData, m_materialBuffer.GetAddressOf());
        }
    }

    // ロード完了フラグを立てる
    m_isLoaded = true;
}

/*
 * @brief 毎フレーム呼ばれる、実際の3Dモデル描画処理
 *
 * @param context ゲームコンテキスト
 * @param torchPos 松明のワールド座標
 * @param torchColor 松明の色
 * @param torchRange 松明の届く範囲
 * @param cameraPos カメラのワールド座標
 * @param view ビュー行列
 * @param proj プロジェクション行列
 * @param owner 所有しているゲームオブジェクト
 * @param showHitboxes デバッグ用のヒットボックス表示フラグ
 *
 * @return なし
 */
void MeshRendererComponent::Render(GameContext& context, const DirectX::XMFLOAT3& /*cameraPos*/,
                                   DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, GameObject* owner,
                                   bool /*showHitboxes*/)
{
    // UIからの変更等で再ロードが必要な場合はロード処理を実行
    if (m_needsLoad)
    {
        LoadModel(context, modelPath, texturePath);
        m_needsLoad = false;
    }

    // ロードが完了していない、またはオーナーが存在しない場合は描画をスキップ
    if (!m_isLoaded || !m_model || !owner)
        return;

    // 描画用のデバイスコンテキストを取得
    auto deviceContext = context.deviceResources.GetD3DDeviceContext();

    // オーナーオブジェクトからワールド座標と回転を取得
    DirectX::SimpleMath::Vector3 pos = owner->GetPosition();
    DirectX::SimpleMath::Vector3 rot = owner->GetRotation();

    // スケール、回転、平行移動の行列を生成し、ワールド変換行列を作成する
    auto scaleMat = DirectX::SimpleMath::Matrix::CreateScale(scale);
    auto rotMat = DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(rot.y, rot.x, rot.z);
    auto posMat = DirectX::SimpleMath::Matrix::CreateTranslation(pos);
    DirectX::SimpleMath::Matrix world = scaleMat * rotMat * posMat;

    // CMOモデルで、テクスチャが指定されていない場合
    if (!m_useCustomShader)
    {
        // Fog設定をモデルのエフェクトへ反映
        m_model->UpdateEffects(
            [&](DirectX::IEffect* effect)
            {
                if (auto* fogEffect = dynamic_cast<DirectX::IEffectFog*>(effect))
                {
                    fogEffect->SetFogEnabled(context.fogEnabled);
                    fogEffect->SetFogColor(context.fogColor);
                    fogEffect->SetFogStart(context.fogStart);
                    fogEffect->SetFogEnd(context.fogEnd);
                }
            });

        m_model->Draw(deviceContext, context.commonStates, world, view, proj, false,
                      [&]()
                      {
                          // カリングを行わない
                          deviceContext->RSSetState(context.commonStates.CullNone());
                      });
    }
    // テクスチャがあるモデルの場合
    else
    {
        // トランスフォーム行列をシェーダー向けに転置してバッファへ更新
        TransformBufferData tb = {};
        tb.world = DirectX::XMMatrixTranspose(world);
        tb.view = DirectX::XMMatrixTranspose(view);
        tb.projection = DirectX::XMMatrixTranspose(proj);
        deviceContext->UpdateSubresource(m_transformBuffer.Get(), 0, nullptr, &tb, 0, 0);

        // ライト情報をバッファへ更新
        deviceContext->UpdateSubresource(m_lightBuffer.Get(), 0, nullptr, &context.currentLightData, 0, 0);

        // カスタム描画パイプラインを使用してモデルを描画
        m_model->Draw(
            deviceContext, context.commonStates, world, view, proj, false,
            [&]()
            {
                // バックフェイスカリングを行わない
                deviceContext->RSSetState(context.commonStates.CullNone());

                // 使用するテクスチャを決定
                auto& rm = ResourceManager::GetInstance();
                ID3D11ShaderResourceView* texToUse =
                    m_texture ? m_texture.Get() : rm.GetWhiteTexture(context.deviceResources.GetD3DDevice()).Get();

                // ピクセルシェーダーにテクスチャをセット
                deviceContext->PSSetShaderResources(0, 1, &texToUse);

                // テクスチャサンプラーをリニアに設定
                auto sampler = context.commonStates.LinearWrap();
                deviceContext->PSSetSamplers(0, 1, &sampler);

                // カスタムの頂点・ピクセルシェーダーを適用
                if (m_vertexShader)
                {
                    deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
                }
                if (m_pixelShader)
                {
                    deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);
                }

                // 頂点の入力レイアウトを適用
                if (m_inputLayout)
                    deviceContext->IASetInputLayout(m_inputLayout.Get());

                // 各定数バッファをシェーダーにバインドする
                ID3D11Buffer* buffers[] = {m_transformBuffer.Get(), m_lightBuffer.Get(), m_materialBuffer.Get()};
                deviceContext->VSSetConstantBuffers(0, 3, buffers);
                deviceContext->PSSetConstantBuffers(0, 3, buffers);
            });
    }
}

/*
 * @brief 現在のコンポーネントの状態をJSONに書き出して保存する
 *
 * @return 構築されたJSONオブジェクト
 */
nlohmann::json MeshRendererComponent::SaveToJson() const
{
    nlohmann::json j;
    j["type"] = GetTypeName();

    // パス文字列を保存
    j["modelPath"] = modelPath;
    j["texturePath"] = texturePath;

    // スケールベクトルを配列形式で保存
    j["scale"] = {scale.x, scale.y, scale.z};

    return j;
}

/*
 * @brief JSONデータからコンポーネントの状態を復元する
 *
 * @param j 読み込む対象のJSONデータ
 *
 * @return なし
 */
void MeshRendererComponent::LoadFromJson(const nlohmann::json& j)
{
    // パス文字列を復元
    modelPath = j.value("modelPath", "");
    texturePath = j.value("texturePath", "");

    // スケールを安全にチェックして復元
    if (j.contains("scale") && j["scale"].is_array() && j["scale"].size() == 3)
    {
        scale = DirectX::SimpleMath::Vector3(j["scale"][0], j["scale"][1], j["scale"][2]);
    }
}

/*
 * @brief インスタンス化の完了時に呼ばれるコールバック
 *
 * @param context ゲームコンテキスト
 *
 * @return なし
 */
void MeshRendererComponent::OnInstantiated(GameContext& context)
{
    // モデルパスが設定されている場合、初回ロード処理を実行する
    if (!modelPath.empty())
    {
        LoadModel(context, modelPath, texturePath);
    }
}