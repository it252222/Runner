#pragma once
#include "GameContext.h"
#include <string>
#include <vector>
#include <memory>
#include <DirectXMath.h>
#include <SimpleMath.h>
#include <SpriteBatch.h>
#include <SpriteFont.h>
#include <CommonStates.h>
#include <wrl/client.h>

/**
 * @brief 複数階層のマップCSVと敵配置JSONを編集・保存するステージエディタクラス。
 */
class StageEditor
{
private:
    // 定数パラメーター
    static constexpr int DEFAULT_MAP_WIDTH = 30;
    static constexpr int DEFAULT_MAP_HEIGHT = 30;

    // グリッド座標と3Dワールド座標の変換係数
    static constexpr float TILE_WORLD_SIZE = 4.0f; // 1マスあたりのワールド幅・階層間の高さ
    static constexpr float FLOOR_BASE_Y = -2.0f;   // 0に配置される敵の基準Y座標

    // 右側サイドバーUIのレイアウト寸法（ピクセル）
    static constexpr float SIDEBAR_WIDTH = 260.0f;
    static constexpr float BUTTON_HEIGHT = 25.0f;
    static constexpr float BUTTON_PADDING_X = 10.0f;

    // CSVに保存されるタイルID
    static constexpr int TILE_NONE = 0;     // 床（空き・消しゴム兼用）
    static constexpr int TILE_WALL = 1;     // 壁
    static constexpr int TILE_EXIT = 2;     // 出口
    static constexpr int TILE_STAIRS_N = 3; // 階段（上向き）
    static constexpr int TILE_STAIRS_E = 4; // 階段（右向き）
    static constexpr int TILE_STAIRS_S = 5; // 階段（下向き）
    static constexpr int TILE_STAIRS_W = 6; // 階段（左向き）

    // エディタ専用の配置ツールID（CSVには書き出さずJSONのenemiesへ保存。ID 7は未使用）
    static constexpr int TOOL_ENEMY_START = 8; // 敵の初期位置
    static constexpr int TOOL_ENEMY_ROUTE = 9; // 敵の巡回チェックポイント

    // 編集用としてエディタ内で一時的に保持する敵のデータ構造
    struct EditorEnemyData
    {
        DirectX::SimpleMath::Vector3 startPos;                 // 敵の初期ワールド座標
        bool hasStart = false;                                 // 初期位置が配置済みか
        std::vector<DirectX::SimpleMath::Vector3> checkpoints; // 巡回ルートのワールド座標リスト
    };

public:
    // 公開関数
    StageEditor();

    // 描画リソースと初期状態を準備
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context);

    // キー・マウス入力を処理し、UI操作・カメラ移動・タイルや敵の編集を行う
    void Update(GameContext& context);

    // マップグリッド、隣接階の階段オニオンスキン、敵マーカー、右サイドバーを描画する
    void Render(GameContext& context);

    // 指定JSONの対象マップ設定と各階層CSVを読み込む
    void LoadMapData(const std::string& jsonPath, int mapIndex);

    // 余白を自動トリムした上で、全階層CSVとJSONを更新して保存する
    void SaveMapData(const std::string& jsonPath, int mapIndex);

private:
    // 内部関数
    void LoadCSV(int floorIdx, const std::string& path); // 指定パスのCSVをm_grid3Dへ展開
    void SaveCSV(int floorIdx, const std::string& path); // m_grid3Dをカンマ区切りCSVで保存
    void AddNewFloor();                                  // 重複しないFloor_N.csv名で新規階層を追加
    void DeleteCurrentFloor();                           // 選択中階層をリストから除外
    void ResizeMap();                                    // 全階層の配列サイズをm_mapWidth x m_mapHeightへ同期
    void TrimMap();                                      // 原点を維持しつつ右端・下端の全0領域を切り詰め

    void SetDebugMessage(const std::wstring& message, float duration = 3.0f); // 左下通知テキストを更新
    void CreateBlankTexture(ID3D11Device* device);                            // 単色矩形描画用の1x1白テクスチャ生成
    DirectX::SimpleMath::Color GetTileColor(int tileId) const;                // タイル・ツールIDに対応する表示色を取得

    // エディタの内部データ
    std::vector<std::vector<std::vector<int>>> m_grid3D; // マップ本体 [floor][y][x]
    std::vector<std::string> m_csvPaths;                 // 各階層に対応するCSVファイルパス

    std::string m_jsonPath = "Resources/Map/MapConfig.json"; // 読込元・保存先のJSONパス
    int m_mapIndex = 0;                                      // JSON内"maps"配列の対象インデックス

    int m_currentFloorIdx = 0;        // 現在編集・表示中の階層インデックス
    int m_selectedTileId = TILE_WALL; // キャンバス左クリック時に配置するタイル/ツールID

    int m_mapWidth = 0;  // 全階層共通の横マス数
    int m_mapHeight = 0; // 全階層共通の縦マス数

    std::vector<EditorEnemyData> m_editorEnemies; // 編集中の敵データ一覧
    int m_currentEnemyIdx = 0;                    // 現在選択中の敵インデックス

    // 描画・UI用リソースとカメラ制御
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;             // 2D矩形・文字描画バッチ
    std::unique_ptr<DirectX::CommonStates> m_states;                 // ブレンド・サンプラーステート
    std::unique_ptr<DirectX::SpriteFont> m_font;                     // 描画用フォント
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture; // 1x1テクスチャ

    DirectX::SimpleMath::Vector2 m_cameraPos; // 画面中心に映すキャンバス上のカメラ座標
    float m_zoom = 32.0f;                     // 1マスあたりの描画サイズ

    // 前フレームのマウス状態
    int m_prevScrollWheelValue = 0;
    bool m_prevMiddleButton = false;
    bool m_prevLeftButton = false;
    bool m_prevRightButton = false;
    DirectX::SimpleMath::Vector2 m_dragStartMousePos;  // 中ドラッグ開始時のマウス座標
    DirectX::SimpleMath::Vector2 m_dragStartCameraPos; // 中ドラッグ開始時のカメラ座標

    // 前フレームのキー状態
    bool m_prevQ = false; // 下の階層へ移動
    bool m_prevE = false; // 上の階層へ移動
    bool m_prevS = false; // 保存
    bool m_prevN = false; // 新規階層追加
    bool m_prevT = false; // 手動トリム

    // デバッグメッセージ表示用
    std::wstring m_debugMessage; // 画面左下に表示する通知メッセージ
    float m_debugTimer = 0.0f;   // 残り表示時間
};