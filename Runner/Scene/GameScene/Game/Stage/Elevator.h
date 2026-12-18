#pragma once
#include "GameContext.h"
#include <DirectXMath.h>
#include <SimpleMath.h>
#include <DirectXCollision.h>
#include <memory>
#include <string>
#include <wrl/client.h>
#include <Model.h>

// ステージの脱出地点となるエレベーターの制御・描画を行うクラス
class Elevator
{
public:
    // エレベーターの進行状況を示す列挙型
    enum class State
    {
        Open,    // ドアが開いて待機中の状態
        Closing, // ドアが閉まっている最中のアニメーション状態
        Fading   // ドアが閉まりきり、画面が暗転している状態
    };

    Elevator();

    void Initialize(GameContext& context, DirectX::SimpleMath::Vector3 pos, float rotY);
    void Update(float dt);
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);

    bool IsLookingAtButton(const DirectX::SimpleMath::Vector3& cameraPos,
                           const DirectX::SimpleMath::Vector3& cameraForward) const;
    bool TryInteract(const DirectX::SimpleMath::Vector3& cameraPos, const DirectX::SimpleMath::Vector3& cameraForward);

    bool CheckCollision(const DirectX::BoundingSphere& playerSphere) const;
    bool RayCast(const DirectX::XMFLOAT3& start, const DirectX::XMFLOAT3& end) const;

    State GetState() const
    {
        return m_state;
    }
    float GetFadeAlpha() const
    {
        return m_fadeAlpha;
    }
    DirectX::SimpleMath::Vector3 GetButtonWorldPosition() const;

private:
    // レイアウト・アニメーション定数
    static constexpr float WALL_SIZE = 4.0f;      // エレベーターの壁の幅・高さ
    static constexpr float WALL_THICKNESS = 0.2f; // 当たり判定として設定する壁の厚み
    static constexpr float DOOR_WIDTH = 2.0f;     // ドア1枚あたりの幅
    static constexpr float DOOR_HEIGHT = 4.0f;    // ドアの高さ

    static constexpr float WALL_CENTER_Y = 2.0f;   // 壁の中心のY座標
    static constexpr float DOOR_CENTER_Z = 1.9f;   // 原点からドアまでのZ軸方向の距離
    static constexpr float DOOR_SLIDE_DIST = 1.8f; // ドアが閉まる際のスライド距離

    static constexpr float BUTTON_SIZE = 0.2f; // 当たり判定を持つ操作ボタンのサイズ

    static const DirectX::SimpleMath::Vector3 BUTTON_LOCAL_POS; // エレベーター内でのボタンのローカル座標

    static constexpr float DOOR_CLOSE_SPEED = 0.5f; // ドアが閉まる際のアニメーション速度
    static constexpr float FADE_SPEED = 0.5f;       // 脱出成功時の画面暗転の速度

    static constexpr float INTERACT_MAX_DIST = 3.0f;       // プレイヤーがボタンを押せる最大距離
    static constexpr float INTERACT_DOT_THRESHOLD = 0.92f; // ボタンを視認していると判定する内積の閾値

    // シェーダーに渡すための変換行列データ構造体（b0）
    struct TransformBufferData
    {
        DirectX::XMMATRIX world;
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX projection;
    };

    // シェーダーに渡すためのマテリアルパラメータ構造体（b2）
    struct MaterialBuffer
    {
        float metallic;       // 金属度合い
        float smoothness;     // 滑らかさ
        float lightIntensity; // 光の受光強度
        float padding[5];     // 32バイト分のパディング
    };

    // エレベーターの状態
    DirectX::SimpleMath::Vector3 m_position;       // エレベーターが配置されているワールド座標の中心位置
    DirectX::SimpleMath::Vector3 m_buttonWorldPos; // 事前計算済みのボタンのワールド座標
    float m_rotationY;                             // エレベーターのY軸回転角度
    State m_state;                                 // エレベーターの現在の状態

    float m_doorCloseProgress; // ドアの閉まり具合を示す進行度
    float m_fadeAlpha;         // 脱出時の画面暗転のアルファ値

    // 3Dモデル関連リソース
    std::shared_ptr<DirectX::Model> m_elevatorModel;     // エレベーター本体の3Dモデル
    std::shared_ptr<DirectX::Model> m_elevatorLeftDoor;  // 左ドアの3Dモデル
    std::shared_ptr<DirectX::Model> m_elevatorRightDoor; // 右ドアの3Dモデル

    // カスタムシェーダーのリソース
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_transformBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_lightBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_materialBuffer;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture;

    // フォグ設定のキャッシュ
    bool m_hasFogCache = false;
    bool m_cachedFogEnabled = false;
    DirectX::SimpleMath::Color m_cachedFogColor;
    float m_cachedFogStart = 0.0f;
    float m_cachedFogEnd = 0.0f;

    // 当たり判定・視線遮蔽用のコライダー
    DirectX::BoundingOrientedBox m_backWallBox;  // エレベーター奥の壁の当たり判定
    DirectX::BoundingOrientedBox m_leftWallBox;  // エレベーター左側の壁の当たり判定
    DirectX::BoundingOrientedBox m_rightWallBox; // エレベーター右側の壁の当たり判定
    DirectX::BoundingOrientedBox m_doorBox;      // 閉鎖時のドア部分の当たり判定
};