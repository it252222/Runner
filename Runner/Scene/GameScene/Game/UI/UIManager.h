#pragma once
#include "GameContext.h"
#include "../Player/Player.h"
#include "../Stage/Stage.h"
#include "InteractUI.h"
#include "MinimapUI.h"
#include "StaminaUI.h"
#include "HeartbeatUI.h"
#include "TextRenderer.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <DirectXMath.h>
#include <SimpleMath.h>
#include <wrl/client.h>
#include <SpriteBatch.h>
#include <CommonStates.h>

class UIManager
{
public:
    UIManager();

    void Initialize(GameContext& context, Stage* stage);
    void Update(GameContext& context, const Player* player,
                const std::vector<DirectX::SimpleMath::Vector3>& enemyPositions);
    void Render(GameContext& context, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj);
    void RenderTutorialTexts(GameContext& context, TextRenderer* textRenderer,
                             const std::vector<class TutorialTextComponent*>& activeTexts);

private:
    // UIモジュールのインスタンス
    std::unique_ptr<InteractUI> m_interactUI;   // 3D空間上のターゲット矢印
    std::unique_ptr<MinimapUI> m_minimapUI;     // 画面右上のレーダー/ミニマップ
    std::unique_ptr<StaminaUI> m_staminaUI;     // 画面左下のスタミナゲージ
    std::unique_ptr<HeartbeatUI> m_heartbeatUI; // 敵との距離UI

    // プレイヤーのインタラクト状態
    bool m_canInteract = false;            // 現在インタラクト可能な対象を見ているか
    DirectX::XMFLOAT3 m_interactTargetPos{}; // インタラクト対象のワールド座標

    // 画面全体にオーバーレイ表示する操作説明などのテクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_operationUITexture;
    float m_operationTexWidth = 0.0f;
    float m_operationTexHeight = 0.0f;

    // チュートリアルテキスト変換キャッシュ
    std::unordered_map<std::string, std::wstring> m_tutorialTextCache;

    // 2D描画ユーティリティ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<DirectX::CommonStates> m_states;
};