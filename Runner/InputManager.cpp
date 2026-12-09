#include "pch.h"
#include "InputManager.h"
#include <algorithm>
#include <cmath>

/*
 * 入力方法 マウス
 * 0 : 左クリック
 * 1 : ホイールクリック
 * 2 : 右クリック
 * 3 : マウスサイドボタン１
 * 以下続く
 */

/**
 * @brief InputManagerクラスのコンストラクタ。デバイスの初期化およびデフォルトのアクションを行う
 */
InputManager::InputManager()
{
    m_keyboard = std::make_unique<DirectX::Keyboard>();
    m_mouse = std::make_unique<DirectX::Mouse>();
    m_gamePad = std::make_unique<DirectX::GamePad>();

    // デフォルトのアクション設定
    BindAction("Jump", DirectX::Keyboard::Space, GamepadButton::A);
    BindAction("Interact", DirectX::Keyboard::F, GamepadButton::X, 0);
    BindAction("Dash", DirectX::Keyboard::LeftShift, GamepadButton::LeftShoulder);
    BindAction("Inventory", DirectX::Keyboard::Tab, GamepadButton::Y);
    BindAction("CameraToggle", DirectX::Keyboard::F5, GamepadButton::RightStick);
    BindAction("Menu", DirectX::Keyboard::Escape, GamepadButton::Menu);

    // デフォルトの軸設定
    BindAxis("Forward", DirectX::Keyboard::W, DirectX::Keyboard::S, GamepadAxis::LeftStickY);
    BindAxis("Right", DirectX::Keyboard::D, DirectX::Keyboard::A, GamepadAxis::LeftStickX);
}

/**
 * @brief マウスのウィンドウ関連付けなど、入力を初期化する
 *
 * @param window アプリケーションのウィンドウハンドル
 */
void InputManager::Initialize(HWND window)
{
    // マウスのウィンドウ関連付け
    if (m_mouse)
    {
        m_mouse->SetWindow(window);
    }
}

/**
 * @brief キーボード、マウス、ゲームパッドの状態およびトラッカーを毎フレーム更新する
 */
void InputManager::Update()
{
    // キーボード状態の更新
    if (m_keyboard)
    {
        m_keyboardState = m_keyboard->GetState();
        m_keyboardTracker.Update(m_keyboardState);
    }

    // マウス状態の更新
    if (m_mouse)
    {
        m_mouseState = m_mouse->GetState();
        m_mouseTracker.Update(m_mouseState);
    }

    // ゲームパッド状態の更新
    if (m_gamePad)
    {
        m_gamePadState = m_gamePad->GetState(DEFAULT_GAMEPAD_INDEX);
        if (m_gamePadState.IsConnected())
        {
            m_gamePadTracker.Update(m_gamePadState);
        }
        else
        {
            m_gamePadTracker.Reset();
        }
    }
}

/**
 * @brief ビューポート領域を考慮してスケーリングされたマウス状態を取得する
 *
 * @return 変換後のマウス状態
 */
DirectX::Mouse::State InputManager::GetMouseState() const
{
    DirectX::Mouse::State state = m_mouseState;

    // 論理サイズに合わせたスケーリング計算
    if (m_viewW > 0.0f && m_viewH > 0.0f)
    {
        state.x = static_cast<int>((state.x - m_viewX) * m_scaleX);
        state.y = static_cast<int>((state.y - m_viewY) * m_scaleY);
    }
    return state;
}

/**
 * @brief 指定したマウスボタンが押された瞬間かを判定する
 *
 * @param button 判定するマウスボタン
 *
 * @return 押された瞬間であればtrue
 */
bool InputManager::IsMouseButtonDown(MouseButton button) const
{
    // マウスボタンの状態をトラッカーで判定
    switch (button)
    {
        case MouseButton::Left:
            return m_mouseTracker.leftButton == DirectX::Mouse::ButtonStateTracker::PRESSED;
        case MouseButton::Right:
            return m_mouseTracker.rightButton == DirectX::Mouse::ButtonStateTracker::PRESSED;
        case MouseButton::Middle:
            return m_mouseTracker.middleButton == DirectX::Mouse::ButtonStateTracker::PRESSED;
        case MouseButton::X1:
            return m_mouseTracker.xButton1 == DirectX::Mouse::ButtonStateTracker::PRESSED;
        case MouseButton::X2:
            return m_mouseTracker.xButton2 == DirectX::Mouse::ButtonStateTracker::PRESSED;
    }
    return false;
}

/**
 * @brief 指定したマウスボタンが離された瞬間かを判定する
 *
 * @param button 判定するマウスボタン
 *
 * @return 離された瞬間であればtrue
 */
bool InputManager::IsMouseButtonUp(MouseButton button) const
{
    // マウスボタンの状態をトラッカーで判定
    switch (button)
    {
        case MouseButton::Left:
            return m_mouseTracker.leftButton == DirectX::Mouse::ButtonStateTracker::RELEASED;
        case MouseButton::Right:
            return m_mouseTracker.rightButton == DirectX::Mouse::ButtonStateTracker::RELEASED;
        case MouseButton::Middle:
            return m_mouseTracker.middleButton == DirectX::Mouse::ButtonStateTracker::RELEASED;
        case MouseButton::X1:
            return m_mouseTracker.xButton1 == DirectX::Mouse::ButtonStateTracker::RELEASED;
        case MouseButton::X2:
            return m_mouseTracker.xButton2 == DirectX::Mouse::ButtonStateTracker::RELEASED;
    }
    return false;
}

/**
 * @brief 指定したマウスボタンが押し続けられているかを判定する
 *
 * @param button 判定するマウスボタン
 *
 * @return 押し続けられていればtrue
 */
bool InputManager::IsMouseButtonHeld(MouseButton button) const
{
    // マウスボタンの状態を現在の状態で判定
    switch (button)
    {
        case MouseButton::Left:
            return m_mouseState.leftButton;
        case MouseButton::Right:
            return m_mouseState.rightButton;
        case MouseButton::Middle:
            return m_mouseState.middleButton;
        case MouseButton::X1:
            return m_mouseState.xButton1;
        case MouseButton::X2:
            return m_mouseState.xButton2;
    }
    return false;
}

/**
 * @brief 指定したゲームパッドボタンが押し続けられているかを判定する
 *
 * @param button 判定するゲームパッドボタン
 *
 * @return 押し続けられていればtrue
 */
bool InputManager::IsGamePadButtonHeld(GamepadButton button) const
{
    // ゲームパッドが接続されていない場合はfalseを返す
    if (!m_gamePadState.IsConnected())
        return false;

    // ゲームパッドボタンの状態を現在の状態で判定
    switch (button)
    {
        case GamepadButton::A:
            return m_gamePadState.buttons.a;
        case GamepadButton::B:
            return m_gamePadState.buttons.b;
        case GamepadButton::X:
            return m_gamePadState.buttons.x;
        case GamepadButton::Y:
            return m_gamePadState.buttons.y;
        case GamepadButton::LeftStick:
            return m_gamePadState.buttons.leftStick;
        case GamepadButton::RightStick:
            return m_gamePadState.buttons.rightStick;
        case GamepadButton::LeftShoulder:
            return m_gamePadState.buttons.leftShoulder;
        case GamepadButton::RightShoulder:
            return m_gamePadState.buttons.rightShoulder;
        case GamepadButton::DPadUp:
            return m_gamePadState.dpad.up;
        case GamepadButton::DPadDown:
            return m_gamePadState.dpad.down;
        case GamepadButton::DPadLeft:
            return m_gamePadState.dpad.left;
        case GamepadButton::DPadRight:
            return m_gamePadState.dpad.right;
        case GamepadButton::Menu:
            return m_gamePadState.buttons.menu;
        case GamepadButton::View:
            return m_gamePadState.buttons.view;
        default:
            return false;
    }
}

/**
 * @brief 指定したゲームパッドボタンが押された瞬間かを判定する
 *
 * @param button 判定するゲームパッドボタン
 *
 * @return 押された瞬間であればtrue
 */
bool InputManager::IsGamePadButtonDown(GamepadButton button) const
{
    // ゲームパッドが接続されていない場合はfalseを返す
    if (!m_gamePadState.IsConnected())
        return false;
    auto targetState = DirectX::GamePad::ButtonStateTracker::PRESSED;

    // ゲームパッドボタンの状態をトラッカーで判定
    switch (button)
    {
        case GamepadButton::A:
            return m_gamePadTracker.a == targetState;
        case GamepadButton::B:
            return m_gamePadTracker.b == targetState;
        case GamepadButton::X:
            return m_gamePadTracker.x == targetState;
        case GamepadButton::Y:
            return m_gamePadTracker.y == targetState;
        case GamepadButton::LeftStick:
            return m_gamePadTracker.leftStick == targetState;
        case GamepadButton::RightStick:
            return m_gamePadTracker.rightStick == targetState;
        case GamepadButton::LeftShoulder:
            return m_gamePadTracker.leftShoulder == targetState;
        case GamepadButton::RightShoulder:
            return m_gamePadTracker.rightShoulder == targetState;
        case GamepadButton::DPadUp:
            return m_gamePadTracker.dpadUp == targetState;
        case GamepadButton::DPadDown:
            return m_gamePadTracker.dpadDown == targetState;
        case GamepadButton::DPadLeft:
            return m_gamePadTracker.dpadLeft == targetState;
        case GamepadButton::DPadRight:
            return m_gamePadTracker.dpadRight == targetState;
        case GamepadButton::Menu:
            return m_gamePadTracker.menu == targetState;
        case GamepadButton::View:
            return m_gamePadTracker.view == targetState;
        default:
            return false;
    }
}

/**
 * @brief 指定したゲームパッドボタンが離された瞬間かを判定します。
 *
 * @param button 判定するゲームパッドボタン
 * @return 離された瞬間であればtrue
 */
bool InputManager::IsGamePadButtonUp(GamepadButton button) const
{
    // ゲームパッドが接続されていない場合はfalseを返す
    if (!m_gamePadState.IsConnected())
        return false;
    auto targetState = DirectX::GamePad::ButtonStateTracker::RELEASED;

    // ゲームパッドボタンの状態をトラッカーで判定
    switch (button)
    {
        case GamepadButton::A:
            return m_gamePadTracker.a == targetState;
        case GamepadButton::B:
            return m_gamePadTracker.b == targetState;
        case GamepadButton::X:
            return m_gamePadTracker.x == targetState;
        case GamepadButton::Y:
            return m_gamePadTracker.y == targetState;
        case GamepadButton::LeftStick:
            return m_gamePadTracker.leftStick == targetState;
        case GamepadButton::RightStick:
            return m_gamePadTracker.rightStick == targetState;
        case GamepadButton::LeftShoulder:
            return m_gamePadTracker.leftShoulder == targetState;
        case GamepadButton::RightShoulder:
            return m_gamePadTracker.rightShoulder == targetState;
        case GamepadButton::DPadUp:
            return m_gamePadTracker.dpadUp == targetState;
        case GamepadButton::DPadDown:
            return m_gamePadTracker.dpadDown == targetState;
        case GamepadButton::DPadLeft:
            return m_gamePadTracker.dpadLeft == targetState;
        case GamepadButton::DPadRight:
            return m_gamePadTracker.dpadRight == targetState;
        case GamepadButton::Menu:
            return m_gamePadTracker.menu == targetState;
        case GamepadButton::View:
            return m_gamePadTracker.view == targetState;
        default:
            return false;
    }
}

/**
 * @brief アクション名にキー、ゲームパッドボタン、マウスボタンをバインドする
 *
 * @param actionName アクション名
 * @param key キーボードのキー
 * @param padBtn ゲームパッドのボタン
 * @param mouseBtn マウスボタンのインデックス
 */
void InputManager::BindAction(const std::string& actionName, DirectX::Keyboard::Keys key, GamepadButton padBtn,
                              int mouseBtn)
{
    // アクションバインディングを作成してマップに追加
    m_actions[actionName] = ActionBinding{key, padBtn, mouseBtn};
}

/**
 * @brief 軸名にプラス・マイナス方向のキーおよびゲームパッド軸をバインドする
 *
 * @param axisName 軸名
 * @param posKey 正方向のキー
 * @param negKey 負方向のキー
 * @param padAxis ゲームパッドの軸
 */
void InputManager::BindAxis(const std::string& axisName, DirectX::Keyboard::Keys posKey, DirectX::Keyboard::Keys negKey,
                            GamepadAxis padAxis)
{
    // 軸バインディングを作成してマップに追加
    m_axes[axisName] = AxisBinding{posKey, negKey, padAxis};
}

/**
 * @brief 指定したアクションが押されているかを返す
 *
 * @param actionName アクション名
 *
 * @return 押されていればtrue
 */
bool InputManager::GetAction(const std::string& actionName) const
{
    // アクションが存在するかを確認
    auto it = m_actions.find(actionName);
    if (it == m_actions.end())
        return false;

    // アクションにバインドされたキー、マウスボタン、ゲームパッドボタンの状態を確認
    const auto& b = it->second;
    if (b.key != DirectX::Keyboard::None && m_keyboardState.IsKeyDown(b.key))
    {
        return true;
    }
    if (b.mouseButton != -1 && IsMouseButtonHeld(static_cast<MouseButton>(b.mouseButton)))
    {
        return true;
    }
    if (b.padButton != GamepadButton::None && IsGamePadButtonHeld(b.padButton))
    {
        return true;
    }

    return false;
}

/**
 * @brief 指定したアクションが押された瞬間かを返す
 *
 * @param actionName アクション名
 *
 * @return 押された瞬間であればtrue
 */
bool InputManager::GetActionDown(const std::string& actionName) const
{
    // アクションが存在するかを確認
    auto it = m_actions.find(actionName);
    if (it == m_actions.end())
        return false;

    // アクションにバインドされたキー、マウスボタン、ゲームパッドボタンの状態を確認
    const auto& b = it->second;
    if (b.key != DirectX::Keyboard::None && m_keyboardTracker.IsKeyPressed(b.key))
    {
        return true;
    }
    if (b.mouseButton != -1 && IsMouseButtonDown(static_cast<MouseButton>(b.mouseButton)))
    {
        return true;
    }
    if (b.padButton != GamepadButton::None && IsGamePadButtonDown(b.padButton))
    {
        return true;
    }

    return false;
}

/**
 * @brief 指定したアクションが離された瞬間かを返す
 *
 * @param actionName アクション名
 *
 * @return 離された瞬間であればtrue
 */
bool InputManager::GetActionUp(const std::string& actionName) const
{
    // アクションが存在するかを確認
    auto it = m_actions.find(actionName);
    if (it == m_actions.end())
        return false;

    // アクションにバインドされたキー、マウスボタン、ゲームパッドボタンの状態を確認
    const auto& b = it->second;
    if (b.key != DirectX::Keyboard::None && m_keyboardTracker.IsKeyReleased(b.key))
    {
        return true;
    }
    if (b.mouseButton != -1 && IsMouseButtonUp(static_cast<MouseButton>(b.mouseButton)))
    {
        return true;
    }
    if (b.padButton != GamepadButton::None && IsGamePadButtonUp(b.padButton))
    {
        return true;
    }

    return false;
}

/**
 * @brief 指定した軸の入力値を取得する
 *
 * @param axisName 軸名
 *
 * @return 入力値
 */
float InputManager::GetAxis(const std::string& axisName) const
{
    // 軸が存在するかを確認
    auto it = m_axes.find(axisName);
    if (it == m_axes.end())
        return 0.0f;

    // バインディングを取得
    const auto& b = it->second;
    float value = 0.0f;

    // キーボード入力
    if (b.positiveKey != DirectX::Keyboard::None && m_keyboardState.IsKeyDown(b.positiveKey))
    {
        value += 1.0f;
    }
    if (b.negativeKey != DirectX::Keyboard::None && m_keyboardState.IsKeyDown(b.negativeKey))
    {
        value -= 1.0f;
    }

    // ゲームパッド入力
    if (m_gamePadState.IsConnected() && b.padAxis != GamepadAxis::None)
    {
        // ゲームパッドの軸値を取得
        float padValue = 0.0f;
        switch (b.padAxis)
        {
            case GamepadAxis::LeftStickX:
                padValue = m_gamePadState.thumbSticks.leftX;
                break;
            case GamepadAxis::LeftStickY:
                padValue = m_gamePadState.thumbSticks.leftY;
                break;
            case GamepadAxis::RightStickX:
                padValue = m_gamePadState.thumbSticks.rightX;
                break;
            case GamepadAxis::RightStickY:
                padValue = m_gamePadState.thumbSticks.rightY;
                break;
            case GamepadAxis::LeftTrigger:
                padValue = m_gamePadState.triggers.left;
                break;
            case GamepadAxis::RightTrigger:
                padValue = m_gamePadState.triggers.right;
                break;
            default:
                break;
        }
        // ゲームパッドの軸値がキーボード入力よりも大きい場合はゲームパッドの値を優先
        if (std::abs(padValue) > std::abs(value))
        {
            value = padValue;
        }
    }

    // -1.0から1.0にクランプ
    return std::clamp(value, AXIS_MIN_VALUE, AXIS_MAX_VALUE);
}