#pragma once

class Game;

// エディタパネルの基底クラス
class IEditorPanel
{
public:
    virtual ~IEditorPanel() = default;

    // エディタパネルの描画処理
    virtual void Draw(Game* game) = 0;
};