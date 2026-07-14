// Item.h
#pragma once
#include <string>
#include <vector>
#include <memory>
#include <d3d11.h>
#include <SimpleMath.h>
#include <Model.h>
#include <CommonStates.h>
#include <Effects.h>
#include "../ResourceManager.h"

class Item
{
public:
    Item(const std::string& name, const std::vector<std::vector<bool>>& shape, int value = 0,
         const std::wstring& modelPath = L"", float uiScale = 40.0f,
         DirectX::SimpleMath::Vector3 uiRot = DirectX::SimpleMath::Vector3::Zero)
        : m_name(name), m_shape(shape), m_value(value), m_modelPath(modelPath), m_uiScale(uiScale), m_uiRotation(uiRot)
    {
    }
    virtual ~Item() = default;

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

    // ★追加: アイテムの価値（スコア）を取得
    int GetValue() const
    {
        return m_value;
    }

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

    void DrawIcon(ID3D11DeviceContext* context, DirectX::CommonStates& states, DirectX::SimpleMath::Matrix view,
                  DirectX::SimpleMath::Matrix proj, DirectX::SimpleMath::Vector3 screenPos)
    {
        if (!m_model && !m_modelPath.empty())
        {
            Microsoft::WRL::ComPtr<ID3D11Device> device;
            context->GetDevice(&device);
            DirectX::EffectFactory fx(device.Get());
            fx.SetDirectory(L"Resources/Models");
            m_model = ResourceManager::GetInstance().GetModelCMO(device.Get(), m_modelPath, fx);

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

        if (m_model)
        {
            DirectX::SimpleMath::Matrix world = DirectX::SimpleMath::Matrix::CreateScale(m_uiScale) *
                                                DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(
                                                    m_uiRotation.y, m_uiRotation.x + DirectX::XM_PI, m_uiRotation.z) *
                                                DirectX::SimpleMath::Matrix::CreateTranslation(screenPos);
            m_model->Draw(context, states, world, view, proj);
        }
    }

protected:
    std::string m_name;
    std::vector<std::vector<bool>> m_shape;
    int m_value; // ★追加: アイテムの価値

    std::wstring m_modelPath;
    float m_uiScale;
    DirectX::SimpleMath::Vector3 m_uiRotation;
    std::shared_ptr<DirectX::Model> m_model;
};

// ==========================================
// 派生クラスの作成例
// ==========================================

class PotionItem : public Item
{
public:
    // ★価値 1,200 を追加
    PotionItem() : Item("Potion", {{true}}, 1200)
    {
    }
};

class SpecialGunPartItem : public Item
{
public:
    // ★価値 35,000 を追加
    SpecialGunPartItem() : Item("Gun Part", {{true, true, true}, {false, false, true}}, 35000)
    {
    }
};

class LargeItem : public Item
{
public:
    // ★価値 5,000 を追加
    LargeItem()
        : Item("Large Item", {{true, true, true, true}, {true, true, true, true}, {true, true, true, true}}, 5000)
    {
    }
};

class GoldenBarItem : public Item
{
public:
    GoldenBarItem()
        : Item("Golden Bar", 
            {
                {true, true, true}, 
                {true, true, true}
            },
            150000, 
            L"Resources/Models/GoldenBar.cmo",
            40.0f,
            DirectX::SimpleMath::Vector3(0, DirectX::XM_PIDIV4, 0))
    {
    }
};

class UtahTeapotItem : public Item
{
public:
    UtahTeapotItem()
        : Item("Utah_Teapot",
            {
                {true,true,true},
                {true,true,true},
                {true,true,true}
            },
            400000,
            L"Resources/Models/Utah_Teapot.sdkmesh",
            25.0f,
            DirectX::SimpleMath::Vector3(0, DirectX::XM_PIDIV4, 0))
    {
    }
};