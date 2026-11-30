#pragma once
#include <string>
#include <vector>
#include <memory>
#include <d3d11.h>
#include <SimpleMath.h>
#include <Model.h>
#include <CommonStates.h>
#include <Effects.h>
#include "../GameEngine/Engine/System/ResourceManager.h"

class Item
{
public:
    Item(const std::string& name, const std::vector<std::vector<bool>>& shape, int value = 0,
         const std::wstring& modelPath = L"", float uiScale = 40.0f,
         DirectX::SimpleMath::Vector3 uiRot = DirectX::SimpleMath::Vector3::Zero, const std::wstring& description = L"")
        : m_name(name), m_shape(shape), m_value(value), m_modelPath(modelPath), m_uiScale(uiScale), m_uiRotation(uiRot),
          m_description(description)
    {
    }

    virtual ~Item() = default;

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
        return m_shape.empty() ? 0 : (int)m_shape[0].size();
    }
    int GetHeight() const
    {
        return (int)m_shape.size();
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
        m_shape = newShape;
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
    void DrawIcon(ID3D11DeviceContext* context, DirectX::CommonStates& states, DirectX::SimpleMath::Matrix view,
                  DirectX::SimpleMath::Matrix proj, DirectX::SimpleMath::Vector3 screenPos)
    {
        if (!m_model && !m_modelPath.empty())
        {
            // デバイスを取得
            Microsoft::WRL::ComPtr<ID3D11Device> device;
            context->GetDevice(&device);
            DirectX::EffectFactory fx(device.Get());
            // モデルのディレクトリを設定
            fx.SetDirectory(L"Resources/Models");
            // モデルの拡張子を判定する
            if (m_modelPath.find(L".cmo") != std::wstring::npos)
            {
                m_model = ResourceManager::GetInstance().GetModelCMO(device.Get(), m_modelPath, fx);
            }
            else
            {
                m_model = ResourceManager::GetInstance().GetModel(device.Get(), m_modelPath, fx);
            }

            // モデルのエフェクトを更新して、ライティングを有効にする
            if (m_model)
            {
                m_model->UpdateEffects(
                    [](DirectX::IEffect* effect)
                    {
                        auto basic = dynamic_cast<DirectX::BasicEffect*>(effect);
                        if (basic)
                        {
                            basic->SetLightingEnabled(true);
                            basic->EnableDefaultLighting();
                            basic->SetAmbientLightColor(DirectX::XMVectorSet(0.5f, 0.5f, 0.5f, 1.0f));
                        }
                    });
            }
        }

        // モデルがロードされていれば描画する
        if (m_model)
        {
            DirectX::SimpleMath::Matrix world = DirectX::SimpleMath::Matrix::CreateScale(m_uiScale) *
                                                DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(
                                                m_uiRotation.y, m_uiRotation.x + DirectX::XM_PI, m_uiRotation.z) *
                                                DirectX::SimpleMath::Matrix::CreateTranslation(screenPos);

            m_model->Draw(context, states, world, view, proj, false,
                          [&]() { context->RSSetState(states.CullClockwise()); });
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
    void DrawInspect(ID3D11DeviceContext* context, DirectX::CommonStates& states, DirectX::SimpleMath::Matrix view,
                     DirectX::SimpleMath::Matrix proj, DirectX::SimpleMath::Vector3 screenPos, float rotationY = 0.0f)
    {
        if (m_model)
        {
            DirectX::SimpleMath::Matrix world =
                DirectX::SimpleMath::Matrix::CreateScale(m_uiScale * INSPECT_MODEL_SCALE_MULTIPLIER) *
                DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(rotationY, m_uiRotation.x + DirectX::XM_PI,
                                                                    m_uiRotation.z) *
                DirectX::SimpleMath::Matrix::CreateTranslation(screenPos);

            m_model->Draw(context, states, world, view, proj, false,
                          [&]() { context->RSSetState(states.CullClockwise()); });
        }
    }

protected:
    static constexpr float INSPECT_MODEL_SCALE_MULTIPLIER = 3.5f; // 詳細確認画面での拡大倍率

    std::string m_name;                     // アイテム名
    std::vector<std::vector<bool>> m_shape; // インベントリでの占有マス形状
    int m_value;                            // アイテムの価値
    std::wstring m_description;             // アイテムの説明文

    std::wstring m_modelPath;                  // 3Dモデルのファイルパス
    float m_uiScale;                           // UI上のアイコン表示スケール
    DirectX::SimpleMath::Vector3 m_uiRotation; // UI表示時の初期回転角度
    std::shared_ptr<DirectX::Model> m_model;   // 共有3Dモデルリソース
};

// 個別アイテムクラス

// 金塊アイテム
class GoldenBarItem : public Item
{
public:
    GoldenBarItem()
        : Item("Golden Bar", {{true, true, true}, {true, true, true}}, 5000, L"Resources/Models/GoldenBar.cmo", 40.0f,
               DirectX::SimpleMath::Vector3(0, DirectX::XM_PIDIV4, 0),
               L"純金の重厚な延べ棒。\n暗闇の中でも鮮やかに輝いている。\n極めて高価である。")
    {
    }
};

// ティーポットアイテム
class UtahTeapotItem : public Item
{
public:
    UtahTeapotItem()
        : Item("Utah_Teapot", {
            {true, true}, 
            {true, true}, }, 4000,
               L"Resources/Models/Utah_Teapot.sdkmesh", 25.0f, DirectX::SimpleMath::Vector3(0, DirectX::XM_PIDIV4, 0),
               L"何の変哲もない普通のティーポット\nなぜだか親しみのある形をしている")
    {
    }
};

// ヒューズアイテム
class FuseItem : public Item
{
public:
    FuseItem()
        : Item("Fuse", {{true}}, 500, L"Resources/Models/Fuse.cmo", 350.0f,
               DirectX::SimpleMath::Vector3(0, DirectX::XM_PIDIV4, 0),
               L"電気を通すヒューズ\nこれがあれば扉が開きそうだ")
    {
    }
};