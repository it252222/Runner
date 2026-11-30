#pragma once
#include <nlohmann/json.hpp>

class GameObject;
class ICollisionSource;
struct GameContext;

// すべてのコンポーネントの基底クラス
class IComponent
{
public:
    virtual ~IComponent() = default;

    /*
     * @brief コンポーネントの型名を取得する
     * 
     * @return コンポーネントの型名
     */
    virtual const char* GetTypeName() const = 0;

    /*
     * @brief Inspectorを描画する
     * 
     * @return 値が変更されたら true
     */
    virtual bool DrawInspector() = 0;

    /*
     * @brief 毎フレームの更新処理
     * 
     * @param dt 前のフレームからの経過時間
     * @param owner コンポーネントを所有するGameObject
     * @param collisionSource 衝突ソース
     */
    virtual void Update(float /*dt*/, GameObject* /*owner*/, const ICollisionSource* /*collisionSource*/)
    {
    }

    /*
     * @brief 描画処理
     * 
     * @param context ゲームコンテキスト
     * @param cameraPos カメラの位置
     * @param view ビュー行列
     * @param proj プロジェクション行列
     * @param owner コンポーネントを所有するGameObject
     * @param showHitboxes ヒットボックスを表示するかどうか
     */
    virtual void Render(GameContext& /*context*/, const DirectX::XMFLOAT3& /*cameraPos*/, DirectX::CXMMATRIX /*view*/,
                        DirectX::CXMMATRIX /*proj*/, GameObject* /*owner*/, bool /*showHitboxes*/)
    {
    }

    /*
     * @brief JSONにコンポーネントのデータを保存する
     * 
     * @return シリアライズされたJSONデータ
     */
    virtual nlohmann::json SaveToJson() const
    {
        nlohmann::json j;
        j["type"] = GetTypeName();
        return j;
    }
    /*
     * @brief JSONからコンポーネントのデータを読み込む
     * 
     * @param j 読み込むJSONデータ
     */
    virtual void LoadFromJson(const nlohmann::json& /*j*/)
    {
    }

    /*
     * @brief コンポーネントがインスタンス化された際の処理
     * 
     * @param context ゲームコンテキスト
     */
    virtual void OnInstantiated(GameContext& /*context*/)
    {
    }
};