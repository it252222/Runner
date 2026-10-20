#pragma once
#include <DirectXMath.h>
#include <string>
#include <optional>
#include <functional>

class ComponentOwner; // 前方宣言

// Rayの構造体
struct PickingRay
{
    DirectX::XMFLOAT3 origin;
    DirectX::XMFLOAT3 direction;
};

// 選択されたオブジェクトの情報を保持する構造体
struct SelectedObjectInfo
{
    std::string name;   // オブジェクトの名前
    std::string id; // オブジェクトのID
    DirectX::XMFLOAT3 position; // オブジェクトの位置
    DirectX::XMFLOAT3 rotation; // オブジェクトの向き（オイラー角など）

    // Positionを実体へ反映するためのコールバック
    std::function<void(const DirectX::XMFLOAT3&)> setPosition;

    // Rotationを実体へ反映するためのコールバック
    std::function<void(const DirectX::XMFLOAT3&)> setRotation;

    // ファイルへ永続化するためのコールバック
    std::function<void()> saveToFile;

    // 名前を変更するためのコールバック関数
    std::function<void(const std::string&)> setName;

    // オブジェクト削除用のコールバック
    std::function<void()> deleteObject;

    // このオブジェクトが持つコンポーネント一覧へのポインタ
    ComponentOwner* componentOwner = nullptr;

    // 子オブジェクトの階層情報を保持するリスト
    std::vector<SelectedObjectInfo> children;
};

// エンジンとゲーム間で選択情報を共有するシングルトン
class EditorSelection
{
public:
    // シングルトンのインスタンスを取得する
    static EditorSelection& GetInstance()
    {
        static EditorSelection instance;
        return instance;
    }

    // ピッキングレイの管理
    void SetPickingRay(const PickingRay& ray)
    {
        m_ray = ray;
        m_hasRay = true;
    }
    // ピッキングレイを取得し、取得後はリセットする
    bool PopPickingRay(PickingRay& outRay)
    {
        if (m_hasRay)
        {
            outRay = m_ray;
            m_hasRay = false;
            return true;
        }
        return false;
    }

    // 選択オブジェクトの管理
    void SetSelectedObject(const SelectedObjectInfo& info)
    {
        m_selectedObject = info;
    } // 選択オブジェクトを設定する
    void ClearSelection()
    {
        m_selectedObject.reset();
    } // 選択をクリアする
    const std::optional<SelectedObjectInfo>& GetSelectedObject() const
    {
        return m_selectedObject;
    } // 選択オブジェクトを取得する

private:
    // シングルトンのコンストラクタを非公開にする
    EditorSelection() = default;

    PickingRay m_ray{};                                 // ピッキングレイの情報
    bool m_hasRay = false;                              // ピッキングレイが有効かどうかのフラグ
    std::optional<SelectedObjectInfo> m_selectedObject; // 選択されたオブジェクトの情報
};