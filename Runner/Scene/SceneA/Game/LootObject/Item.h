// Item.h
#pragma once
#include <string>
#include <vector>

class Item
{
public:
    // shape: trueが実体のあるマス、falseが空洞のマス
    Item(const std::string& name, const std::vector<std::vector<bool>>& shape) : m_name(name), m_shape(shape)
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

    // グリッド上での幅と高さを取得
    int GetWidth() const
    {
        return m_shape.empty() ? 0 : (int)m_shape[0].size();
    }
    int GetHeight() const
    {
        return (int)m_shape.size();
    }

    // --- 【追加】時計回りに90度回転させる関数 ---
    void Rotate()
    {
        int oldHeight = GetHeight();
        if (oldHeight == 0)
            return;
        int oldWidth = GetWidth();

        // 縦横のサイズを入れ替えた新しい配列を作成する
        std::vector<std::vector<bool>> newShape(oldWidth, std::vector<bool>(oldHeight));

        for (int y = 0; y < oldHeight; ++y)
        {
            for (int x = 0; x < oldWidth; ++x)
            {
                // 時計回りの90度回転：
                newShape[x][oldHeight - 1 - y] = m_shape[y][x];
            }
        }
        m_shape = newShape; // 新しい形を適用
    }

protected:
    std::string m_name;
    std::vector<std::vector<bool>> m_shape;
};

// ==========================================
// 派生クラスの作成例
// ==========================================

// 例：1x1の小さなアイテム（回復薬など）
class PotionItem : public Item
{
public:
    PotionItem() : Item("Potion", {{true}})
    {
    } // 1x1の形
};

// 例：逆L字型の特殊な形のアイテム（銃のストックやマガジンなど）
class SpecialGunPartItem : public Item
{
public:
    SpecialGunPartItem()
        : Item("Gun Part", {
                               {true, true, true},  // ■■■
                               {false, false, true} // □□■
                           })
    {
    }
};

class LargeItem : public Item
{
public:
    LargeItem()
        : Item("Large Item", {
                                 {true, true, true, true}, // ■■■■
                                 {true, true, true, true}, // ■■■■
                                 {true, true, true, true}  // ■■■■
                             })
    {
    }
};

class GoldenBarItem : public Item
{
public:
    GoldenBarItem() : Item("Golden Bar", {
                                 {true, true, true}, 
                                 {true, true, true}
                                 })
    {
    }
};