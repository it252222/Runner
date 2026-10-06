#pragma once

class Game; // Gameクラスの前方宣言

// すべてのエディタパネルの基底クラス
class IEditorPanel
{
public:
    virtual ~IEditorPanel() = default;

    // 毎フレーム呼ばれる描画処理
    virtual void Draw(Game* game) = 0;
};