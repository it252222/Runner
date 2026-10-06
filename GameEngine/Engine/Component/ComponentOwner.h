#pragma once
#include "IComponent.h"
#include <vector>
#include <memory>

// コンポーネントを保持できるオブジェクトの基底クラス
class ComponentOwner
{
public:
    virtual ~ComponentOwner() = default;

    template <typename T, typename... Args>
    T* AddComponent(Args&&... args)
    {
        auto comp = std::make_unique<T>(std::forward<Args>(args)...);
        T* ptr = comp.get();
        m_components.push_back(std::move(comp));
        return ptr;
    }

    template <typename T>
    T* GetComponent() const
    {
        for (auto& c : m_components)
        {
            if (auto* casted = dynamic_cast<T*>(c.get()))
                return casted;
        }
        return nullptr;
    }

    template <typename T>
    bool RemoveComponent()
    {
        for (auto it = m_components.begin(); it != m_components.end(); ++it)
        {
            if (dynamic_cast<T*>(it->get()))
            {
                m_components.erase(it);
                return true;
            }
        }
        return false;
    }

    const std::vector<std::unique_ptr<IComponent>>& GetAllComponents() const
    {
        return m_components;
    }

    void AddComponent(std::unique_ptr<IComponent> component)
    {
        if (component)
        {
            m_components.push_back(std::move(component));
        }
    }

private:
    std::vector<std::unique_ptr<IComponent>> m_components;
};