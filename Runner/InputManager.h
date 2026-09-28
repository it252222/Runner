#pragma once
#pragma once
#include <Keyboard.h>
#include <Mouse.h>
#include <memory>
#include <Windows.h>

class InputManager
{
public:
    static InputManager& GetInstance()
    {
        static InputManager instance;
        return instance;
    }

    void Initialize(HWND window);
    void Update();

    // エンジン側からゲーム画面の表示領域を教える関数
    void SetGameViewRect(float x, float y, float w, float h, float logicalW, float logicalH)
    {
        m_viewX = x;
        m_viewY = y;
        m_viewW = w;
        m_viewH = h;
        m_logicalW = logicalW;
        m_logicalH = logicalH;
    }

    // トラッカーへのアクセスを提供
    DirectX::Keyboard::KeyboardStateTracker& GetKeyboardTracker()
    {
        return m_keyboardTracker;
    }
    DirectX::Mouse::ButtonStateTracker& GetMouseTracker()
    {
        return m_mouseTracker;
    }

    // 現在のステートを取得したい場合
    DirectX::Keyboard::State GetKeyboardState() const
    {
        return m_keyboardState;
    }
    DirectX::Mouse::State GetMouseState() const
    {
        DirectX::Mouse::State state = m_mouseState;

        if (m_viewW > 0 && m_viewH > 0)
        {
            // ImGuiウィンドウ内の相対座標へ
            float relX = state.x - m_viewX;
            float relY = state.y - m_viewY;

            // 仮想キャンバスの論理サイズへのスケーリング
            state.x = static_cast<int>(relX * (m_logicalW / m_viewW));
            state.y = static_cast<int>(relY * (m_logicalH / m_viewH));
        }

        return state;
    }

private:
    InputManager();
    ~InputManager() = default;
    InputManager(const InputManager&) = delete;
    InputManager& operator=(const InputManager&) = delete;

    std::unique_ptr<DirectX::Keyboard> m_keyboard;
    std::unique_ptr<DirectX::Mouse> m_mouse;

    DirectX::Keyboard::KeyboardStateTracker m_keyboardTracker;
    DirectX::Mouse::ButtonStateTracker m_mouseTracker;

    DirectX::Keyboard::State m_keyboardState{};
    DirectX::Mouse::State m_mouseState{};

    float m_viewX = 0; // ゲーム画面の表示領域の左上X座標
    float m_viewY = 0; // ゲーム画面の表示領域の左上Y座標
    float m_viewW = 0; // ゲーム画面の表示領域の幅
    float m_viewH = 0; // ゲーム画面の表示領域の高さ

    float m_logicalW = 0; // 仮想キャンバスの幅
    float m_logicalH = 0; // 仮想キャンバスの高さ
};