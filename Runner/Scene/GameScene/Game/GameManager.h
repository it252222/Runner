#pragma once
#include <memory>
#include <vector>
#include <string>
#include <DirectXMath.h>
#include <SpriteBatch.h>
#include "GameContext.h"
#include "Stage/Stage.h"
#include "Stage/Floor.h"
#include "Player/Player.h"
#include "Enemy/Enemy.h"
#include "UI/UIManager.h"
#include "MapData.h"
#include "Stage/ReflectionMap.h"
#include "../GameEngine/Engine/System/PrefabManager.h"
#include "TextRenderer.h"
#include "../../../SettingsUI.h"
#include "../GameEngine/EditorSelection.h"

// GameObjectの前方宣言
class GameObject;
class TutorialTextComponent;

class GameManager
{
private:
    // --- アイテムドロップ ---
    static constexpr float ITEM_DROP_Y_OFFSET = 0.5f; // アイテムドロップ時のY軸オフセット
    static constexpr float ITEM_DROP_SCATTER = 1.0f;  // アイテムドロップ時の散らばり幅

    // ポップアップテキスト
    static constexpr float POPUP_TEXT_OFFSET_Y = 45.0f;    // ポップアップテキストのY軸オフセット
    static constexpr float POPUP_TEXT_HALF_WIDTH = 150.0f; // ポップアップテキストの幅の半分
    static constexpr float POPUP_TEXT_HALF_HEIGHT = 30.0f; // ポップアップテキストの高さの半分
    static constexpr float POPUP_TEXT_SCALE = 1.4f;        // ポップアップテキストのスケール

    // パス・名前・文言
    static constexpr const char* MAP_CONFIG_PATH = "Resources/Map/MapConfig.json";         // マップ設定ファイル
    static constexpr const wchar_t* FONT_PATH = L"Resources/font/Lubrifont_18.spritefont"; // UI用フォント

    // カメラ
    static constexpr float CAMERA_FOV_DEGREES = 70.0f; // 通常カメラの視野角
    static constexpr float CAMERA_NEAR_Z = 0.1f;       // 通常カメラのニアクリップ
    static constexpr float CAMERA_FAR_Z = 100.0f;      // 通常カメラのファークリップ

    // ライティング
    static constexpr float LEGACY_LIGHT_RANGE_DEFAULT = 1.0f; // 旧ライトパラメータの既定の範囲
    static constexpr float EDITOR_LIGHT_RANGE = 1000.0f;      // エディタカメラ使用時のライト範囲
    static constexpr float ENEMY_LIGHT_HEIGHT_OFFSET = 1.2f;  // 敵のライトを置く高さ（足元から）
    static constexpr float TORCH_LIGHT_INTENSITY = 1.0f;      // プレイヤーの懐中電灯の強さ
    static constexpr int DRIP_MAP_SLOT = 4;                   // 壁シェーダーの水滴マスク用テクスチャスロット

    // 敵との判定・描画範囲
    static constexpr float ENEMY_CATCH_DISTANCE = 2.0f;   // 敵がプレイヤーを捕まえる距離
    static constexpr float ENEMY_PICK_RADIUS = 1.0f;      // 敵をレイキャストで選択する際の球の半径
    static constexpr int ACTIVE_FLOOR_RANGE = 1;          // 更新・描画対象とする階層差の上限
    static constexpr float ENEMY_RENDER_DISTANCE = 40.0f; // 敵を描画する最大距離
    static constexpr float BEHIND_CAMERA_CULL_Z = -2.0f;  // ビュー空間Zがこの値未満なら描画しない

    // エレベーター
    static constexpr float ESCAPE_FADE_THRESHOLD = 1.0f; // フェードがこの値以上になったら脱出成功とする

    // オブジェクトのスポーン位置
    static constexpr float EMPTY_OBJECT_SPAWN_HEIGHT = 1.0f;  // 空オブジェクトをプレイヤーの上方に置く高さ
    static constexpr float EMPTY_OBJECT_SPAWN_FORWARD = 2.0f; // 空オブジェクトをプレイヤーの前方に置く距離
    static constexpr float PREFAB_SPAWN_DISTANCE = 2.0f;      // プレハブをプレイヤーの前方に置く距離
    static constexpr float PREFAB_SPAWN_HEIGHT = 1.0f;        // プレハブをプレイヤーの上方に置く高さ

public:
    // シングルトンインスタンスの取得
    static GameManager* GetInstance()
    {
        return s_instance;
    }

    GameManager();
    ~GameManager();

    // ステージ・プレイヤー・UI等の初期化
    void Initialize(GameContext& gameContext, const std::string& mapConfigPath = MAP_CONFIG_PATH,
                    bool isTutorial = false);

    void Update(GameContext& gameContext); // 毎フレームの更新
    void Render(GameContext& gameContext); // 毎フレームの描画

    // ポーズ状態の設定
    inline void SetPaused(bool paused)
    {
        m_isPaused = paused;
    }

    // オーバーライドカメラの設定
    inline void SetOverrideCamera(DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj, DirectX::XMFLOAT3 pos)
    {
        m_overrideView = view;
        m_overrideProj = proj;
        m_overridePos = pos;
        m_hasOverrideCamera = true;
    }

    // オーバーライドカメラのクリア
    inline void ClearOverrideCamera()
    {
        m_hasOverrideCamera = false;
    }

    // レイとシーン内オブジェクトの当たり判定（エディタでの選択に使用）
    bool Raycast(const DirectX::XMFLOAT3& origin, const DirectX::XMFLOAT3& dir, float& outDist, std::string& outName,
                 DirectX::XMFLOAT3& outPos);

    void CreateEmptyObject();                               // 空のゲームオブジェクトを作成
    void SpawnPrefabInScene(const std::string& prefabName); // プレハブをシーンへ配置
    bool ReparentObject(GameObject* child, GameObject* newParent, bool keepWorldTransform = true);

    bool GetIsPlayerDead() const;    // プレイヤーが死亡したか
    bool GetIsPlayerEscaped() const; // プレイヤーが脱出したか

    // タイトルへ戻るフラグの取得
    inline bool GetReturnToTitle() const
    {
        return m_returnToTitle;
    }

    std::vector<SelectedObjectInfo> GetHierarchyObjects(); // ヒエラルキー表示用のオブジェクト情報を取得

    static std::vector<std::shared_ptr<Item>> s_carriedItems; // 持ち帰りアイテムリスト
    void PrepareResultData();                                 // リザルト画面へ渡すデータを準備

    // プレイヤーへのアクセサ（チュートリアル等で使用）
    Player* GetPlayer() const
    {
        return m_player.get();
    }

private:
    std::unique_ptr<Stage> m_stage;                 // ステージ管理
    std::unique_ptr<Floor> m_floor;                 // 床管理
    std::unique_ptr<Floor> m_ceiling;               // 天井管理
    std::unique_ptr<Player> m_player;               // プレイヤー管理
    std::unique_ptr<ReflectionMap> m_reflectionMap; // 反射マップ管理

    std::vector<std::unique_ptr<Enemy>> m_enemies;              // 敵リスト
    std::vector<DirectX::SimpleMath::Vector3> m_enemyPositions; // UI連携用の敵座標バッファ
    std::vector<TutorialTextComponent*> m_activeTutorialTexts;  // アクティブなチュートリアルテキストバッファ
    std::unique_ptr<UIManager> m_uiManager;                     // UIマネージャー

    bool m_isPlayerEscaped; // プレイヤー脱出フラグ

    bool m_showHitboxes = false; // ヒットボックス表示フラグ

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_whiteTexture; // 白テクスチャ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // スプライトバッチ
    std::unique_ptr<TextRenderer> m_textRenderer;                    // テキストレンダラー
    bool m_canInteractElevator = false;                              // エレベーター操作可能フラグ

    std::unique_ptr<SettingsUI> m_settingsUI; // 設定画面UI
    bool m_isSettingsOpen = false;            // 設定画面オープン中フラグ
    bool m_returnToTitle = false;             // タイトル復帰フラグ

    static GameManager* s_instance;                                 // シングルトンインスタンス
    bool m_isPaused = false;                                        // ポーズ中フラグ
    bool m_hasOverrideCamera = false;                               // カメラオーバーライド中フラグ
    DirectX::XMMATRIX m_overrideView = DirectX::XMMatrixIdentity(); // オーバーライドビュー行列
    DirectX::XMMATRIX m_overrideProj = DirectX::XMMatrixIdentity(); // オーバーライドプロジェクション行列
    DirectX::XMFLOAT3 m_overridePos = {0, 0, 0};                    // オーバーライドカメラ位置

    GameContext* m_currentGameContext = nullptr; // 現在のゲームコンテキスト

    // 現在読み込んでいるマップ設定のパスとチュートリアルモード判定
    std::string m_currentMapPath = MAP_CONFIG_PATH;
    bool m_isTutorialMode = false;

    void SaveCurrentPlayerStart();     // プレイヤーの開始位置を保存
    void SaveEnemyStart(size_t index); // 敵の開始位置を保存
    void SaveMapConfig();              // マップ設定を保存
};