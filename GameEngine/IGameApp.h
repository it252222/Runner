#pragma once
#include <string>
#include <vector>
#include <DirectXMath.h>
#include "EditorSelection.h"

// 前方宣言
class GameObject;
namespace DX
{
    class DeviceResources;
    class StepTimer;
}

// エディタでシーンを切り替えるための情報
struct EditorSceneInfo
{
    std::string name;
    int id;
};

class IGameApp
{
public:
    virtual ~IGameApp() = default;

    // 初期化処理
    virtual void Initialize(DX::DeviceResources* deviceResources, DX::StepTimer* timer) = 0;
    // 更新処理
    virtual void Update() = 0;
    // 描画処理
    virtual void Render() = 0;

    // シーンを切り替えるための情報を取得する
    virtual std::vector<EditorSceneInfo> GetEditorScenes() const = 0;
    // シーンを切り替える
    virtual void ChangeScene(int sceneId) = 0;
    // シーンの再読み込み
    virtual void ReloadCurrentScene() = 0;

    // ウィンドウサイズ変更時の処理
    virtual void OnWindowSizeChanged(int /*width*/, int /*height*/)
    {
    }

    // デバイスの喪失・復元時の処理
    virtual void OnDeviceLost()
    {
    }
    virtual void OnDeviceRestored()
    {
    }

    // エディタで空のオブジェクトを生成するための要求
    virtual void CreateEmptyObject()
    {
    }

    // エディタでPrefabを生成するための要求
    virtual void SpawnPrefabInScene(const std::string& /*prefabName*/)
    {
    }

    // エディタでオブジェクトの親子関係を付け替えるための要求
    virtual bool ReparentObject(GameObject* /*child*/, GameObject* /*newParent*/, bool /*keepWorldTransform*/ = true)
    {
        return false;
    }

    // エディターカメラ用の関数
    virtual void SetOverrideCamera(DirectX::XMMATRIX /*view*/, DirectX::XMMATRIX /*projection*/){};
    virtual void ClearOverrideCamera() {};

    // Hierarchyのシーンオブジェクト表示用
    virtual std::vector<SelectedObjectInfo> GetHierarchyObjects() const
    {
        return {};
    }

    virtual std::vector<SelectedObjectInfo> GetHierarchyObjects()
    {
        return {};
    };
};