#pragma once
#include <Keyboard.h>
#include <Mouse.h>
#include <GamePad.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <Windows.h>

// キーボード、マウス、ゲームパッドからの入力を一括管理するクラス
class InputManager
{
public:
    // マウスボタンの列挙
    enum class MouseButton
    {
        Left,
        Right,
        Middle,
        X1,
        X2
    };

    // ゲームパッドの軸の列挙
    enum class GamepadAxis
    {
        None,
        LeftStickX,
        LeftStickY,
        RightStickX,
        RightStickY,
        LeftTrigger,
        RightTrigger
    };

    // ゲームパッドのボタンの列挙
    enum class GamepadButton
    {
        None,
        A,
        B,
        X,
        Y,
        LeftStick,
        RightStick,
        LeftShoulder,
        RightShoulder,
        DPadUp,
        DPadDown,
        DPadLeft,
        DPadRight,
        Menu,
        View
    };

    struct ActionBinding
    {
        DirectX::Keyboard::Keys key = DirectX::Keyboard::None; // キーボードキー
        GamepadButton padButton = GamepadButton::None;         // ゲームパッドボタン
        int mouseButton = -1;                                  // マウスボタンインデックス
    };

    struct AxisBinding
    {
        DirectX::Keyboard::Keys positiveKey = DirectX::Keyboard::None; // プラス方向キー
        DirectX::Keyboard::Keys negativeKey = DirectX::Keyboard::None; // マイナス方向キー
        GamepadAxis padAxis = GamepadAxis::None;                       // ゲームパッド軸
    };

    // インスタンスの取得
    static InputManager& GetInstance()
    {
        static InputManager instance;
        return instance;
    }

    // 初期化・更新処理
    void Initialize(HWND window);
    void Update();

    // デバイスの状態取得
    DirectX::Keyboard::State GetKeyboardState() const
    {
        return m_keyboardState;
    }
    DirectX::Mouse::State GetMouseState() const;
    DirectX::GamePad::State GetGamePadState() const
    {
        return m_gamePadState;
    }

    DirectX::Keyboard::KeyboardStateTracker& GetKeyboardTracker()
    {
        return m_keyboardTracker;
    }
    DirectX::Mouse::ButtonStateTracker& GetMouseTracker()
    {
        return m_mouseTracker;
    }
    DirectX::GamePad::ButtonStateTracker& GetGamePadTracker()
    {
        return m_gamePadTracker;
    }

    // キーボードの基本判定
    bool IsKeyDown(DirectX::Keyboard::Keys key) const
    {
        return m_keyboardTracker.IsKeyPressed(key);
    }
    bool IsKeyUp(DirectX::Keyboard::Keys key) const
    {
        return m_keyboardTracker.IsKeyReleased(key);
    }
    bool IsKeyHeld(DirectX::Keyboard::Keys key) const
    {
        return m_keyboardState.IsKeyDown(key);
    }

    // マウスの基本判定
    bool IsMouseButtonDown(MouseButton button) const;
    bool IsMouseButtonUp(MouseButton button) const;
    bool IsMouseButtonHeld(MouseButton button) const;

    // ゲームパッドの基本判定
    bool IsGamePadButtonDown(GamepadButton button) const;
    bool IsGamePadButtonUp(GamepadButton button) const;
    bool IsGamePadButtonHeld(GamepadButton button) const;

    // 仮想入力システム
    void BindAction(const std::string& actionName, DirectX::Keyboard::Keys key,
                    GamepadButton padButton = GamepadButton::None, int mouseButton = -1);
    void BindAxis(const std::string& axisName, DirectX::Keyboard::Keys posKey, DirectX::Keyboard::Keys negKey,
                  GamepadAxis padAxis = GamepadAxis::None);

    // アクションの状態取得
    bool GetAction(const std::string& actionName) const;
    bool GetActionDown(const std::string& actionName) const;
    bool GetActionUp(const std::string& actionName) const;

    float GetAxis(const std::string& axisName) const;

    // UI座標変換用のビュー領域設定
    void SetGameViewRect(float x, float y, float w, float h, float logicalW, float logicalH)
    {
        m_viewX = x;
        m_viewY = y;
        m_viewW = w;
        m_viewH = h;
        m_scaleX = (w > 0.0f) ? (logicalW / w) : 1.0f;
        m_scaleY = (h > 0.0f) ? (logicalH / h) : 1.0f;
    }

private:
    std::unique_ptr<DirectX::Keyboard> m_keyboard; // キーボードデバイス
    std::unique_ptr<DirectX::Mouse> m_mouse;       // マウスデバイス
    std::unique_ptr<DirectX::GamePad> m_gamePad;   // ゲームパッドデバイス

    DirectX::Keyboard::KeyboardStateTracker m_keyboardTracker; // キーボードトラッカー
    DirectX::Mouse::ButtonStateTracker m_mouseTracker;         // マウスラッカー
    DirectX::GamePad::ButtonStateTracker m_gamePadTracker;     // ゲームパッドトラッカー

    DirectX::Keyboard::State m_keyboardState{}; // キーボード状態
    DirectX::Mouse::State m_mouseState{};       // マウス状態
    DirectX::GamePad::State m_gamePadState{};   // ゲームパッド状態

    std::unordered_map<std::string, ActionBinding> m_actions; // アクションマップ
    std::unordered_map<std::string, AxisBinding> m_axes;      // 軸マップ

    float m_viewX = 0.0f;  // ビューX座標
    float m_viewY = 0.0f;  // ビューY座標
    float m_viewW = 0.0f;  // ビュー幅
    float m_viewH = 0.0f;  // ビュー高さ
    float m_scaleX = 1.0f; // 論理座標へのXスケール倍率
    float m_scaleY = 1.0f; // 論理座標へのYスケール倍率

    static constexpr int DEFAULT_GAMEPAD_INDEX = 0; // 規定コントローラーインデックス
    static constexpr float AXIS_MAX_VALUE = 1.0f;   // 軸の最大値
    static constexpr float AXIS_MIN_VALUE = -1.0f;  // 軸の最小値

    InputManager();
    ~InputManager() = default;
    InputManager(const InputManager&) = delete;
    InputManager& operator=(const InputManager&) = delete;
};