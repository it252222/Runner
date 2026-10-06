#pragma once
#include <DirectXMath.h>
#include <string>
#include <optional>
#include <functional>

class ComponentOwner;   // 前方宣言

// Rayの構造体
struct PickingRay
{
    DirectX::XMFLOAT3 origin;
    DirectX::XMFLOAT3 direction;
};

// 選択されたオブジェクトの情報を保持する構造体
struct SelectedObjectInfo
{
    std::string name;
    std::string id;
    DirectX::XMFLOAT3 position;

    // Positionを実体へ反映するためのコールバック（nullptrなら編集不可）
    std::function<void(const DirectX::XMFLOAT3&)> setPosition;

    // ファイルへ永続化するためのコールバック（nullptrなら保存不可）
    std::function<void()> saveToFile;

    // 名前を変更するためのコールバック関数
    std::function<void(const std::string&)> setName;

    // オブジェクト削除用のコールバック
    std::function<void()> deleteObject;

    // このオブジェクトが持つコンポーネント一覧へのポインタ（nullptrならコンポーネント編集不可）
    ComponentOwner* componentOwner = nullptr;
};

// エンジンとゲーム間で選択情報を共有するシングルトン
class EditorSelection
{
public:
    static EditorSelection& GetInstance()
    {
        static EditorSelection instance;
        return instance;
    }

    void SetPickingRay(const PickingRay& ray) { m_ray = ray; m_hasRay = true; }
    bool PopPickingRay(PickingRay& outRay)
    {
        if (m_hasRay) { outRay = m_ray; m_hasRay = false; return true; }
        return false;
    }

    //選択オブジェクトの管理
    void SetSelectedObject(const SelectedObjectInfo& info) { m_selectedObject = info; }
    void ClearSelection() { m_selectedObject.reset(); }
    const std::optional<SelectedObjectInfo>& GetSelectedObject() const { return m_selectedObject; }

private:
    EditorSelection() = default;

    PickingRay m_ray{};
    bool m_hasRay = false;
    std::optional<SelectedObjectInfo> m_selectedObject;
};