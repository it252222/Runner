#pragma once
#include "GameContext.h"
#include <DirectXMath.h>
#include <SimpleMath.h>
#include <GeometricPrimitive.h>
#include <DirectXCollision.h>
#include <memory>

class Elevator // ステージの脱出地点となるエレベーターの制御・描画を行うクラス
{
public:
    enum class State
    {
        Open,    // ドアが開いて待機中
        Closing, // ドアが閉まっている最中
        Fading   // ドアが閉まりきり、画面暗転中
    };

    Elevator(); // コンストラクタ

    void Initialize(GameContext& context, DirectX::SimpleMath::Vector3 pos, float rotY); // モデルや当たり判定の初期化
    void Update(float dt); // 状態（ドアの開閉や暗転）の更新
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj); // 3Dモデルの描画

    bool IsLookingAtButton(const DirectX::SimpleMath::Vector3& cameraPos,
                           const DirectX::SimpleMath::Vector3& cameraForward) const; // ボタンを視認しているか判定
    bool TryInteract(const DirectX::SimpleMath::Vector3& cameraPos,
                     const DirectX::SimpleMath::Vector3& cameraForward); // ボタン操作を試みる

    bool CheckCollision(const DirectX::BoundingSphere& playerSphere) const;           // すり抜け防止の当たり判定
    bool RayCast(const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end) const; // 視線やレイの遮蔽判定

    State GetState() const
    {
        return m_state;
    } // 現在の状態を取得
    float GetFadeAlpha() const
    {
        return m_fadeAlpha;
    }                                                            // フェードアウトの進行度(0.0~1.0)を取得
    DirectX::SimpleMath::Vector3 GetButtonWorldPosition() const; // ボタンのワールド座標を取得

private:
    // --- レイアウト・アニメーション定数 ---
    static constexpr float WALL_SIZE = 4.0f;      // 壁のサイズ
    static constexpr float WALL_THICKNESS = 0.2f; // 壁の厚み
    static constexpr float DOOR_WIDTH = 2.0f;     // ドアの幅
    static constexpr float DOOR_HEIGHT = 4.0f;    // ドアの高さ

    static constexpr float WALL_CENTER_Y = 2.0f;   // 壁の中心のY座標
    static constexpr float DOOR_CENTER_Z = 1.9f;   // ドアのZ座標（奥行き位置）
    static constexpr float DOOR_SLIDE_DIST = 1.8f; // ドアが閉まる際のスライド距離

    static constexpr float BUTTON_SIZE = 0.2f;  // ボタンのサイズ
    static constexpr float BUTTON_POS_X = 1.7f; // ボタンのX座標（右壁側）
    static constexpr float BUTTON_POS_Y = 1.5f; // ボタンのY座標（高さ）
    static constexpr float BUTTON_POS_Z = 0.0f; // ボタンのZ座標

    static constexpr float DOOR_CLOSE_SPEED = 0.5f; // ドアの閉まる速度
    static constexpr float FADE_SPEED = 0.5f;       // 暗転の速度

    static constexpr float INTERACT_MAX_DIST = 3.0f;       // ボタンを押せる最大距離
    static constexpr float INTERACT_DOT_THRESHOLD = 0.92f; // ボタンを視認していると判定する内積の閾値

    DirectX::SimpleMath::Vector3 m_position; // エレベーターのワールド座標
    float m_rotationY;                       // エレベーターのY軸回転角度
    State m_state;                           // 現在の状態

    float m_doorCloseProgress; // ドアの閉まり具合（0.0~1.0）
    float m_fadeAlpha;         // 画面暗転のアルファ値（0.0~1.0）

    std::unique_ptr<DirectX::GeometricPrimitive> m_wallShape;
    std::unique_ptr<DirectX::GeometricPrimitive> m_doorShape;
    std::unique_ptr<DirectX::GeometricPrimitive> m_buttonShape;

    std::unique_ptr<DirectX::BasicEffect> m_effect;
    std::unique_ptr<DirectX::BasicEffect> m_buttonEffect;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;

    DirectX::BoundingOrientedBox m_backWallBox;  // 奥壁の当たり判定
    DirectX::BoundingOrientedBox m_leftWallBox;  // 左壁の当たり判定
    DirectX::BoundingOrientedBox m_rightWallBox; // 右壁の当たり判定
    DirectX::BoundingOrientedBox m_doorBox;      // ドアの当たり判定
};