#pragma once
#include <vector>
#include <memory>
#include <string>     
#include <functional> 

#include "IEditorPanel.h"
#include "IGameApp.h"

// 前方宣言
class Game;

class EditorUIManager
{
public:
    // 初期化処理
    void Initialize();
    // 更新処理
    void Update(Game* game);

    // STOPが押された時の処理
    std::function<void()> OnStopPressed;
    // シーン変更がリクエストされた時の処理
    std::function<void(int)> OnSceneChangeRequested;
    // エディタに表示するシーン一覧
    std::vector<EditorSceneInfo> RegisteredScenes;
    // 空オブジェクトを生成する要求
    std::function<void()> OnCreateEmptyObjectRequested; 
    // プレハブがドロップされた時の受け皿
    std::function<void(const std::string&)> OnPrefabDroppedRequested;

private:
    // 分割したパネルクラスを登録して回す
    std::vector<std::unique_ptr<IEditorPanel>> m_panels;
};