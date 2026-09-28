#include "pch.h"
#include "InputManager.h"

InputManager::InputManager()
{
    m_keyboard = std::make_unique<DirectX::Keyboard>();
    m_mouse = std::make_unique<DirectX::Mouse>();
}

void InputManager::Initialize(HWND window)
{
    if (m_mouse)
    {
        m_mouse->SetWindow(window);
    }
}

void InputManager::Update()
{
    if (m_keyboard)
    {
        m_keyboardState = m_keyboard->GetState();
        m_keyboardTracker.Update(m_keyboardState);
    }

    if (m_mouse)
    {
        m_mouseState = m_mouse->GetState();
        m_mouseTracker.Update(m_mouseState);
    }
}