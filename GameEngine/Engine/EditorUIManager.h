#pragma once
#include <vector>
#include <memory>
#include <string>     
#include <functional> 
#include "IEditorPanel.h"

#include "IGameApp.h"

class Game;

class EditorUIManager
{
public:
    void Initialize();
    void Update(Game* game);

    std::function<void()> OnStopPressed;               // STOPが押された時の処理
    std::function<void(int)> OnSceneChangeRequested;   // シーン変更がリクエストされた時の処理
    std::vector<EditorSceneInfo> RegisteredScenes;     // エディタに表示するシーン一覧

    std::function<void()> OnCreateEmptyObjectRequested; // 空オブジェクトを生成する要求

    // ★追加: プレハブがドロップされた時の窓口
    std::function<void(const std::string&)> OnPrefabDroppedRequested;

private:
    // 分割したパネルクラスを登録して回す
    std::vector<std::unique_ptr<IEditorPanel>> m_panels;
};