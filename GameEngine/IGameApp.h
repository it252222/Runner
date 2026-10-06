#pragma once
#include <string>
#include <vector>
#include <DirectXMath.h>
#include "EditorSelection.h"

// 前方宣言
namespace DX {
    class DeviceResources;
    class StepTimer;
}

struct EditorSceneInfo {
    std::string name;
    int id;
};

class IGameApp
{
public:
    virtual ~IGameApp() = default;

    virtual void Initialize(DX::DeviceResources* deviceResources, DX::StepTimer* timer) = 0;

    virtual void Update() = 0;
    virtual void Render() = 0;

    virtual std::vector<EditorSceneInfo> GetEditorScenes() const = 0;
    virtual void ChangeScene(int sceneId) = 0;
    virtual void ReloadCurrentScene() = 0;

    virtual void OnWindowSizeChanged(int /*width*/, int /*height*/) {}
    virtual void OnDeviceLost() {}
    virtual void OnDeviceRestored() {}

    // エディタで空のオブジェクトを生成するための要求
    virtual void CreateEmptyObject() {}
    virtual void SpawnPrefabInScene(const std::string& prefabName) {} // プレハブ生成の受け皿

    // エディターカメラ用の関数
    virtual void SetOverrideCamera(DirectX::XMMATRIX view, DirectX::XMMATRIX projection) {};
    virtual void ClearOverrideCamera() {};

    // Hierarchyのシーンオブジェクト表示用
    virtual std::vector<SelectedObjectInfo> GetHierarchyObjects() const { return {}; }

    virtual std::vector<SelectedObjectInfo> GetHierarchyObjects() { return {}; };
};