#pragma once
#include <vector>
#include <memory>
#include <string>
#include <functional>

#include "IGameApp.h"

// 前方宣言
class Game;
class GameObject;

// エディタ上のUIを統合的に管理・描画するクラス

class EditorUIManager
{
public:
    // 初期化処理
    void Initialize();

    // 更新処理
    void Update(Game* game);

    // STOPボタンが押された時のコールバック
    std::function<void()> OnStopPressed;

    // シーン変更がリクエストされた時のコールバック
    std::function<void(int)> OnSceneChangeRequested;

    // エディタに表示するシーン情報の一覧
    std::vector<EditorSceneInfo> RegisteredScenes;

    // 空のオブジェクトを生成する要求があった時のコールバック
    std::function<void()> OnCreateEmptyObjectRequested;

    // プレハブがドロップされた時のコールバック
    std::function<void(const std::string&)> OnPrefabDroppedRequested;

    // ヒエラルキー上でオブジェクトの親子関係を付け替える要求があった時のコールバック
    std::function<bool(GameObject*, GameObject*)> OnReparentObjectRequested;
};