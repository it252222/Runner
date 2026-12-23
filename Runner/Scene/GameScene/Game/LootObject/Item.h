#pragma once
#include <string>
#include <vector>
#include <memory>
#include <utility>
#include <wrl/client.h>
#include <d3d11.h>
#include <SimpleMath.h>
#include <Model.h>
#include <CommonStates.h>
#include <Effects.h>
#include <DDSTextureLoader.h>
#include "../GameEngine/Engine/System/ResourceManager.h"

struct GameContext;
class Player;
class Stage;

// アイテムの固有能力から参照する実行コンテキスト
struct ItemUseContext
{
    GameContext* gameContext = nullptr;
    Player* player = nullptr;
    Stage* stage = nullptr;
};

class Item
{
public:
    // メインコンストラクタ
    Item(const std::string& name, const std::vector<std::vector<bool>>& shape, int value = 0,
         const std::wstring& modelPath = L"", const std::wstring& texturePath = L"", float uiScale = 40.0f,
         DirectX::SimpleMath::Vector3 uiRot = DirectX::SimpleMath::Vector3::Zero, const std::wstring& description = L"")
        : m_name(name), m_shape(shape), m_value(value), m_description(description), m_modelPath(modelPath),
          m_texturePath(texturePath), m_uiScale(uiScale), m_uiRotation(uiRot)
    {
    }

    // dds呼び出し互換
    Item(const std::string& name, const std::vector<std::vector<bool>>& shape, int value, const std::wstring& modelPath,
         float uiScale, DirectX::SimpleMath::Vector3 uiRot = DirectX::SimpleMath::Vector3::Zero,
         const std::wstring& description = L"")
        : Item(name, shape, value, modelPath, L"", uiScale, uiRot, description)
    {
    }

    virtual ~Item() = default;

    // 固有能力用フック
    virtual bool CanUse(const ItemUseContext& /*context*/) const
    {
        return false;
    }
    virtual bool OnUse(ItemUseContext& /*context*/)
    {
        return false;
    }
    virtual bool IsConsumable() const
    {
        return false;
    }
    virtual void OnPickup(ItemUseContext& /*context*/)
    {
    }
    virtual void OnHeldUpdate(ItemUseContext& /*context*/, float /*dt*/)
    {
    }

    // ゲッター
    const std::string& GetName() const
    {
        return m_name;
    }
    const std::vector<std::vector<bool>>& GetShape() const
    {
        return m_shape;
    }
    int GetWidth() const
    {
        return m_shape.empty() ? 0 : static_cast<int>(m_shape[0].size());
    }
    int GetHeight() const
    {
        return static_cast<int>(m_shape.size());
    }
    int GetValue() const
    {
        return m_value;
    }
    const std::wstring& GetDescription() const
    {
        return m_description;
    }

    /**
     * @brief インベントリ内でアイテムの形状を90度回転させます。
     */
    void Rotate()
    {
        int oldHeight = GetHeight();
        if (oldHeight == 0)
            return;
        int oldWidth = GetWidth();
        std::vector<std::vector<bool>> newShape(oldWidth, std::vector<bool>(oldHeight));
        for (int y = 0; y < oldHeight; ++y)
            for (int x = 0; x < oldWidth; ++x)
                newShape[x][oldHeight - 1 - y] = m_shape[y][x];
        m_shape = std::move(newShape);
    }

    /**
     * @brief インベントリのマス目に収まるサイズで3Dアイコンとして描画する
     *
     * @param context デバイスコンテキスト
     * @param states コモンステート
     * @param view ビュー行列
     * @param proj 投影行列
     * @param screenPos 画面上の描画位置
     */
    void DrawIcon(ID3D11DeviceContext* context, DirectX::CommonStates& states, const DirectX::SimpleMath::Matrix& view,
                  const DirectX::SimpleMath::Matrix& proj, const DirectX::SimpleMath::Vector3& screenPos)
    {
        EnsureModelLoaded(context);

        if (m_model)
        {
            DirectX::SimpleMath::Matrix world = DirectX::SimpleMath::Matrix::CreateScale(m_uiScale) *
                                                DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(
                                                    m_uiRotation.y, m_uiRotation.x + DirectX::XM_PI, m_uiRotation.z) *
                                                DirectX::SimpleMath::Matrix::CreateTranslation(screenPos);

            m_model->Draw(context, states, world, view, proj, false,
                          [&]() { ApplyCustomRenderState(context, states); });
        }
    }

    /**
     * @brief 詳細画面やリザルト用に、大きなサイズで3Dモデルを描画する
     *
     * @param context デバイスコンテキスト
     * @param states コモンステート
     * @param view ビュー行列
     * @param proj 投影行列
     * @param screenPos 画面上の描画位置
     * @param rotationY 追加のY軸回転角度
     */
    void DrawInspect(ID3D11DeviceContext* context, DirectX::CommonStates& states,
                     const DirectX::SimpleMath::Matrix& view, const DirectX::SimpleMath::Matrix& proj,
                     const DirectX::SimpleMath::Vector3& screenPos, float rotationY = 0.0f)
    {
        EnsureModelLoaded(context);

        if (m_model)
        {
            DirectX::SimpleMath::Matrix world =
                DirectX::SimpleMath::Matrix::CreateScale(m_uiScale * INSPECT_MODEL_SCALE_MULTIPLIER) *
                DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(rotationY, m_uiRotation.x + DirectX::XM_PI,
                                                                    m_uiRotation.z) *
                DirectX::SimpleMath::Matrix::CreateTranslation(screenPos);

            m_model->Draw(context, states, world, view, proj, false,
                          [&]() { ApplyCustomRenderState(context, states); });
        }
    }

private:
    // 描画時のカリング・サンプラー・テクスチャを設定する
    void ApplyCustomRenderState(ID3D11DeviceContext* context, DirectX::CommonStates& states)
    {
        // カリングを行わない
        context->RSSetState(states.CullNone());

        // テクスチャサンプラーをリニアに設定
        auto sampler = states.LinearWrap();
        context->PSSetSamplers(0, 1, &sampler);

        // 個別テクスチャがある場合はピクセルシェーダーにセット
        if (m_texture)
        {
            ID3D11ShaderResourceView* srv = m_texture.Get();
            context->PSSetShaderResources(0, 1, &srv);
        }
    }

    void EnsureModelLoaded(ID3D11DeviceContext* context)
    {
        if (m_model || m_modelPath.empty() || !context)
            return;

        Microsoft::WRL::ComPtr<ID3D11Device> device;
        context->GetDevice(&device);
        DirectX::EffectFactory fx(device.Get());

        // モデルのディレクトリを設定
        const size_t slashPos = m_modelPath.find_last_of(L"/\\");
        if (slashPos != std::wstring::npos)
        {
            fx.SetDirectory(m_modelPath.substr(0, slashPos).c_str());
        }
        else
        {
            fx.SetDirectory(L"Resources/Models");
        }

        auto& rm = ResourceManager::GetInstance();

        // DDSテクスチャが個別に指定されている場合は読み込む
        if (!m_texturePath.empty() && !m_texture)
        {
            const bool isDDS = (m_texturePath.find(L".dds") != std::wstring::npos ||
                                m_texturePath.find(L".DDS") != std::wstring::npos);
            if (isDDS)
            {
                m_texture = rm.GetTextureDDS(device.Get(), m_texturePath.c_str());
            }
            else
            {
                m_texture = rm.GetTexture(device.Get(), m_texturePath.c_str());
            }
        }

        // モデルの拡張子を判定して読み込み
        const bool isCMO = (m_modelPath.size() >= 4 && m_modelPath.compare(m_modelPath.size() - 4, 4, L".cmo") == 0);
        if (isCMO)
        {
            m_model = rm.GetModelCMO(device.Get(), m_modelPath, fx);
        }
        else
        {
            m_model = rm.GetModel(device.Get(), m_modelPath, fx);
        }

        // エフェクトを更新してライティングとDDSテクスチャを適用
        if (m_model)
        {
            if (m_texture)
            {
                // テクスチャ有効版のシェーダーと入力レイアウトを生成させるためBasicEffectへ差し替える
                auto basicEffect = std::make_shared<DirectX::BasicEffect>(device.Get());
                basicEffect->SetTextureEnabled(true);
                basicEffect->SetTexture(m_texture.Get());
                basicEffect->SetLightingEnabled(true);
                basicEffect->EnableDefaultLighting();
                basicEffect->SetAmbientLightColor(DirectX::XMVectorSet(0.6f, 0.6f, 0.6f, 1.0f));

                for (auto& mesh : m_model->meshes)
                {
                    for (auto& part : mesh->meshParts)
                    {
                        part->ModifyEffect(device.Get(), basicEffect, part->isAlpha);
                    }
                }
            }
            else
            {
                m_model->UpdateEffects(
                    [](DirectX::IEffect* effect)
                    {
                        if (auto* basic = dynamic_cast<DirectX::BasicEffect*>(effect))
                        {
                            basic->SetLightingEnabled(true);
                            basic->EnableDefaultLighting();
                            basic->SetAmbientLightColor(DirectX::XMVectorSet(0.5f, 0.5f, 0.5f, 1.0f));
                        }
                    });
            }
        }
    }

protected:
    static constexpr float INSPECT_MODEL_SCALE_MULTIPLIER = 3.5f; // 詳細確認画面での拡大倍率

    std::string m_name;                     // アイテム名
    std::vector<std::vector<bool>> m_shape; // インベントリでの占有マス形状
    int m_value;                            // アイテムの価値
    std::wstring m_description;             // アイテムの説明文

    std::wstring m_modelPath;                                   // 3Dモデルのファイルパス
    std::wstring m_texturePath;                                 // DDSテクスチャのファイルパス
    float m_uiScale;                                            // UI上のアイコン表示スケール
    DirectX::SimpleMath::Vector3 m_uiRotation;                  // UI表示時の初期回転角度
    std::shared_ptr<DirectX::Model> m_model;                    // 共有3Dモデルリソース
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture; // モデルに適用するDDSテクスチャ
};

// 個別アイテムクラス

// 金塊アイテム
class GoldenBarItem : public Item
{
public:
    GoldenBarItem()
        : Item("Golden Bar", {
            {true, true, true}, 
            {true, true, true}
            }, 5000, L"Resources/Models/GoldenBar.cmo",
               L"Resources/Models/GoldenBer.dds", 40.0f, DirectX::SimpleMath::Vector3(0, DirectX::XM_PIDIV4, 0),
               L"純金の重厚な延べ棒。\n暗闇の中でも鮮やかに輝いている。\n極めて高価である。")
    {
    }
};

// ティーポットアイテム
class UtahTeapotItem : public Item
{
public:
    UtahTeapotItem()
        : Item("Utah_Teapot",
               {
                   {true, true},
                   {true, true},
               },
               4000, L"Resources/Models/Utah_Teapot.sdkmesh", L"", 25.0f,
               DirectX::SimpleMath::Vector3(0, DirectX::XM_PIDIV4, 0),
               L"何の変哲もない普通のティーポット\nなぜだか親しみのある形をしている")
    {
    }
};

// ヒューズアイテム
class FuseItem : public Item
{
public:
    FuseItem()
        : Item("Fuse", {{true}}, 500, L"Resources/Models/Fuse.cmo", L"", 350.0f,
               DirectX::SimpleMath::Vector3(0, DirectX::XM_PIDIV4, 0),
               L"電気を通すヒューズ\nこれがあれば扉が開きそうだ")
    {
    }
};

// USBアイテム
class USBItem : public Item
{
public:
    USBItem()
        : Item("USB", {{true}}, 1000, L"Resources/Models/USB.cmo", L"", 25.0f,
               DirectX::SimpleMath::Vector3(0, DirectX::XM_PIDIV4, 0), L"施設のデータが保存されたUSBメモリ。")
    {
    }
};