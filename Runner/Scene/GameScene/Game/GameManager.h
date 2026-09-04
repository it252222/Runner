#pragma once
#include <memory>
#include <vector>
#include <string>
#include <DirectXMath.h>
#include "GameContext.h"
#include "Stage.h"
#include "Torch.h"
#include "Floor.h"
#include "Player/Player.h"
#include "Enemy/Enemy.h"
#include "UI/UIManager.h"
#include "MapData.h"
#include "Stage/ReflectionMap.h"
#include "TextRenderer.h"
#include <SpriteBatch.h>

class GameManager // ゲームシーン全体の進行、配置、描画、判定を管理するクラス
{
public:
    GameManager(); // コンストラクタ

    void Initialize(GameContext& gameContext); // ステージ、キャラクター、UIの初期化
    void Update(GameContext& gameContext);     // 進行、接触判定、UIの更新
    void Render(GameContext& gameContext);     // 3D空間とUIレイヤーの描画

    bool GetIsPlayerDead() const;    // プレイヤーが死亡したかを取得
    bool GetIsPlayerEscaped() const; // プレイヤーが脱出したかを取得

    static std::vector<std::shared_ptr<Item>> s_carriedItems; // 持ち帰ったアイテム（リザルト保存用）
    void PrepareResultData();                                 // 脱出時にインベントリを保存する

private:
    void LoadMapConfig(const std::string& jsonPath); // マップデータの読み込み

private:
    // --- パラメーター定数 ---
    static constexpr float ITEM_DROP_Y_OFFSET = 0.5f; // アイテムドロップ時の高さオフセット
    static constexpr float ITEM_DROP_SCATTER = 1.0f;  // アイテムドロップ時の散らばり具合

    static constexpr float POPUP_TEXT_OFFSET_Y = 45.0f;    // ポップアップテキストのYオフセット
    static constexpr float POPUP_TEXT_HALF_WIDTH = 150.0f; // ポップアップテキストの描画枠（半幅）
    static constexpr float POPUP_TEXT_HALF_HEIGHT = 30.0f; // ポップアップテキストの描画枠（半高）
    static constexpr float POPUP_TEXT_SCALE = 1.4f;        // ポップアップテキストの文字スケール

    std::unique_ptr<Stage> m_stage;
    std::unique_ptr<Torch> m_torch;
    std::unique_ptr<Floor> m_floor;
    std::unique_ptr<Floor> m_ceiling;
    std::unique_ptr<Player> m_player;
    std::unique_ptr<ReflectionMap> m_reflectionMap;

    std::vector<std::unique_ptr<Enemy>> m_enemies;
    std::unique_ptr<UIManager> m_uiManager;
    std::vector<MapData> m_mapDataList;
    int m_currentMapIndex;  // 現在のマップ番号
    bool m_isPlayerEscaped; // 脱出フラグ

    bool m_showHitboxes = false; // 当たり判定の可視化フラグ
    bool m_prevF3 = false;       // 前フレームのF3キー状態
    bool m_prevF = false;        // 前フレームのFキー状態

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture; // UI描画用の白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<TextRenderer> m_textRenderer;
    bool m_canInteractElevator = false; // エレベーターが操作可能圏内にあるか
};