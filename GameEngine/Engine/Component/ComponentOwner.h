#pragma once
#include "IComponent.h"
#include <vector>
#include <memory>

// コンポーネントを保持・管理できるオブジェクトの基底クラス
class ComponentOwner
{
public:
    ComponentOwner() = default;
    virtual ~ComponentOwner() = default;

    // コンポーネントの所有権が曖昧になるため、コピーは禁止する
    ComponentOwner(const ComponentOwner&) = delete;
    ComponentOwner& operator=(const ComponentOwner&) = delete;

    // 所有権の移動
    ComponentOwner(ComponentOwner&&) = default;
    ComponentOwner& operator=(ComponentOwner&&) = default;

    /*
     * @brief 新しいコンポーネントを生成して追加する
     *
     * @tparam T 追加するコンポーネントの型
     * @tparam Args コンポーネントのコンストラクタに渡す引数の型パック
     * @param args コンポーネントのコンストラクタに渡す実際の引数
     *
     * @return 生成されたコンポーネントの生ポインタ
     */
    template <typename T, typename... Args> T* AddComponent(Args&&... args)
    {
        // 指定された型と引数でコンポーネントのインスタンスを生成する
        auto comp = std::make_unique<T>(std::forward<Args>(args)...);
        // 後で返すために生ポインタを取得しておく
        T* ptr = comp.get();
        // コンポーネントリストの末尾に所有権を移動して追加する
        m_components.push_back(std::move(comp));
        return ptr;
    }

    /*
     * @brief 指定した型のコンポーネントを取得する
     *
     * @tparam T 取得したいコンポーネントの型
     *
     * @return 見つかったコンポーネントのポインタ。見つからなければnullptr。
     */
    template <typename T> T* GetComponent() const
    {
        // 保持しているすべてのコンポーネントについてループする
        for (auto& c : m_components)
        {
            // 動的キャストを試みて、指定された型にキャストできればそれを返す
            if (auto* casted = dynamic_cast<T*>(c.get()))
                return casted;
        }
        return nullptr;
    }

    /*
     * @brief 指定した型のコンポーネントを削除する
     *
     * @tparam T 削除したいコンポーネントの型
     *
     * @return 削除に成功した場合はtrue、対象が見つからなかった場合はfalse
     */
    template <typename T> bool RemoveComponent()
    {
        // 保持しているすべてのコンポーネントについてイテレータでループする
        for (auto it = m_components.begin(); it != m_components.end(); ++it)
        {
            // 動的キャストで指定された型かどうかをチェックする
            if (dynamic_cast<T*>(it->get()))
            {
                // 一致した場合はリストから削除し、メモリを解放する
                m_components.erase(it);
                return true;
            }
        }
        return false;
    }

    /*
     * @brief アタッチされているすべてのコンポーネントのリストを取得する
     *
     * @return コンポーネントのユニークポインタを格納したベクターの参照
     */
    const std::vector<std::unique_ptr<IComponent>>& GetAllComponents() const
    {
        return m_components;
    }

    /*
     * @brief 既存のコンポーネントインスタンスを直接追加する
     *
     * @param component 追加するコンポーネントのユニークポインタ
     */
    void AddComponent(std::unique_ptr<IComponent> component)
    {
        // ポインタが有効なら、リストの末尾に所有権を移動して追加する
        if (component)
        {
            m_components.push_back(std::move(component));
        }
    }

private:
    // アタッチされているコンポーネントのリスト
    std::vector<std::unique_ptr<IComponent>> m_components;
};