#include "pch.h"
#include "PrefabManager.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ComponentOwner.h"
#include "GameContext.h"
#include <fstream>

namespace
{
    // JSON保存のインデント
    constexpr int JSON_INDENT_SIZE = 4;
}

/*
 * @brief JSONからオブジェクト階層を再帰的にデシリアライズし、unique_ptrとして返す
 *
 * @param context ゲームコンテキスト
 * @param j デシリアライズするJSONデータ
 *
 * @return 構築されたGameObjectのユニークポインタ
 */
std::unique_ptr<GameObject> GameObject::DeserializeFromJson(GameContext& context, const nlohmann::json& j)
{
    // JSONからオブジェクト名を取得する。キーがない場合はデフォルト名の"Object"を使用
    std::string name = j.value("name", "Object");
    // 取得した名前で新しいGameObjectのインスタンスを生成する
    auto obj = std::make_unique<GameObject>(name);

    // 位置情報がJSONに含まれている場合
    if (j.contains("position"))
    {
        // 座標データを取得
        auto pos = j["position"];
        // オブジェクトのローカル座標として設定
        obj->SetPosition(DirectX::SimpleMath::Vector3(pos[0], pos[1], pos[2]));
    }
    // 回転情報がJSONに含まれている場合
    if (j.contains("rotation"))
    {
        // 回転データを取得
        auto rot = j["rotation"];
        // オブジェクトのローカル回転として設定
        obj->SetRotation(DirectX::SimpleMath::Vector3(rot[0], rot[1], rot[2]));
    }

    // アタッチされているコンポーネントの復元処理
    if (j.contains("components"))
    {
        // JSON配列から各コンポーネントの設定をループで取り出す
        for (const auto& compJson : j["components"])
        {
            // コンポーネントの型名を取得
            std::string type = compJson["type"];
            // PrefabManagerに登録されたファクトリを使ってコンポーネントを動的に生成
            auto comp = PrefabManager::GetInstance().CreateComponentByName(type);

            // 生成に成功した場合
            if (comp)
            {
                // コンポーネント固有のパラメータをJSONから復元
                comp->LoadFromJson(compJson);
                // コンテキストなどを注入するインスタンス化時の初期化処理
                comp->OnInstantiated(context);
                // GameObjectにコンポーネントをアタッチ
                obj->AddComponent(std::move(comp));
            }
        }
    }

    // 子オブジェクトの情報が含まれている場合の再帰的な復元処理
    if (j.contains("children") && j["children"].is_array())
    {
        // 子オブジェクトのJSON配列をループ処理
        for (const auto& childJson : j["children"])
        {
            // 自身と同じDeserializeFromJsonを呼び出して子要素を構築
            auto childObj = DeserializeFromJson(context, childJson);
            // 構築に成功した場合
            if (childObj)
            {
                // ユニークポインタから共有ポインタへ所有権を移し、子として追加
                obj->AddChild(std::shared_ptr<GameObject>(childObj.release()));
            }
        }
    }

    // 完全に構築されたGameObjectを返す
    return obj;
}

/*
 * @brief 新しいコンポーネントの生成関数を登録する
 *
 * @param typeName コンポーネントの型名
 * @param func コンポーネントを生成する関数
 *
 * @return なし
 */
void PrefabManager::RegisterComponent(const std::string& typeName, ComponentFactoryFunc func)
{
    // 型名とそれを生成する関数をマップに紐づけて登録
    m_componentFactories[typeName] = func;
}

/*
 * @brief プレハブデータをファイルから読み込んでキャッシュする
 *
 * @param prefabName プレハブの名前
 * @param filePath ファイルパス
 *
 * @return 読み込みに成功したか
 */
bool PrefabManager::LoadPrefab(const std::string& prefabName, const std::string& filePath)
{
    // 指定されたパスのファイルを読み込みモードで開く
    std::ifstream file(filePath);
    // ファイルが開けなかった場合は失敗
    if (!file.is_open()) return false;

    // ファイルの内容を格納するためのJSONオブジェクト
    nlohmann::json j;
    // ファイルストリームからJSONオブジェクトにパースして流し込む
    file >> j;
    // 後で高速にインスタンス化できるよう、キャッシュに保存
    m_prefabDataCache[prefabName] = j;

    // 成功
    return true;
}

/*
 * @brief キャッシュしたPrefabデータをもとにインスタンス化する
 *
 * @param context ゲームコンテキスト
 * @param prefabName インスタンス化するプレハブ名
 * @param position スポーンさせるワールド座標
 *
 * @return 構築されたGameObjectのユニークポインタ
 */
std::unique_ptr<GameObject> PrefabManager::Instantiate(GameContext& context, const std::string& prefabName,
                                                       const DirectX::XMFLOAT3& position)
{
    // キャッシュの中から指定されたプレハブ名を検索
    auto it = m_prefabDataCache.find(prefabName);
    // キャッシュに存在しない場合は生成できないのでnullptrを返す
    if (it == m_prefabDataCache.end()) return nullptr;

    // キャッシュからJSONデータへの参照を取得
    const nlohmann::json& j = it->second;

    // GameObjectの静的メソッドを使って、JSONから親子階層を含めて再帰的に構築する
    auto gameObject = GameObject::DeserializeFromJson(context, j);

    // 構築に失敗した場合はnullptrを返す
    if (!gameObject)
        return nullptr;

    // 生成時のルートオブジェクトの座標を、引数で指定されたワールド座標で上書き設定する
    gameObject->SetPosition(DirectX::SimpleMath::Vector3(position.x, position.y, position.z));
    // 出どころのプレハブ名を紐づけておく
    gameObject->SetPrefabName(prefabName);

    // 構築済みのオブジェクトを返す
    return gameObject;
}

/*
 * @brief 親子関係やコンポーネントを含めてプレハブとしてファイルに保存する
 *
 * @param obj 保存するオブジェクト
 * @param filePath 保存先のパス
 *
 * @return 保存に成功したか
 */
bool PrefabManager::SavePrefab(ComponentOwner* obj, const std::string& filePath)
{
    // オブジェクトのポインタが不正な場合は保存できない
    if (!obj) return false;

    // ComponentOwnerクラスのポインタから、GameObjectへのダウンキャストを試す
    GameObject* gameObject = dynamic_cast<GameObject*>(obj);
    // キャストできない場合は保存を中断
    if (!gameObject) return false;

    namespace fs = std::filesystem;
    // パスをファイルシステムオブジェクトに変換
    fs::path path(filePath);
    // 保存先の親ディレクトリが存在しない場合は、一連のディレクトリツリーを作成する
    if (path.has_parent_path() && !fs::exists(path.parent_path()))
    {
        fs::create_directories(path.parent_path());
    }

    // ファイルパスから拡張子込みのファイル名だけを抽出
    std::string filename = filePath.substr(filePath.find_last_of("/\\") + 1);
    std::string nameWithoutExt = filename.substr(0, filename.find_last_of("."));

    // データをJSON化する
    nlohmann::json j = gameObject->SerializeToJson();
    // オブジェクト名はプレハブのファイル名と同じになるように上書き
    j["name"] = nameWithoutExt;

    // メモリ上のキャッシュも、いま保存しようとしている最新のJSON内容で更新しておく
    m_prefabDataCache[nameWithoutExt] = j;

    // 出力用ファイルストリームを開く
    std::ofstream file(filePath);
    // ファイルが開けた場合
    if (file.is_open())
    {
        // JSONデータをファイルに書き出す
        file << j.dump(JSON_INDENT_SIZE);
        return true;
    }
    // ファイルが開けなかった場合は失敗
    return false;
}

/*
 * @brief 登録済みのコンポーネント名のリストを取得する
 *
 * @return コンポーネント名のベクター
 */
std::vector<std::string> PrefabManager::GetRegisteredComponentNames() const
{
    // 戻り値用の文字列配列
    std::vector<std::string> names;

    // 登録されているファクトリの辞書をループして型名を収集する
    for (const auto& pair : m_componentFactories)
    {
        names.push_back(pair.first);
    }
    // 収集したリストを返す
    return names;
}

/*
 * @brief 名前を指定してコンポーネントを生成する
 *
 * @param typeName コンポーネント型名
 *
 * @return 生成されたコンポーネント、見つからなければnullptr
 */
std::unique_ptr<IComponent> PrefabManager::CreateComponentByName(const std::string& typeName) const
{
    // 辞書から指定された型名のファクトリ関数を探す
    auto it = m_componentFactories.find(typeName);
    // 見つかった場合
    if (it != m_componentFactories.end())
    {
        // ファクトリ関数を実行してコンポーネントを生成
        return it->second();
    }
    // 未登録のコンポーネント名だった場合は無し
    return nullptr;
}

/*
 * @brief 既存のオブジェクトに対して、指定したプレハブのデータを適用する（コンポーネントの追加・上書きなど）
 *
 * @param obj 適用対象のオブジェクト
 * @param context ゲームコンテキスト
 * @param prefabName 適用するプレハブ名
 *
 * @return 適用に成功したか
 */
bool PrefabManager::ApplyPrefab(GameObject* obj, GameContext& context, const std::string& prefabName)
{
    // 対象オブジェクトが存在しない場合は中断
    if (!obj)
        return false;

    // 適用するプレハブデータをキャッシュから探す
    auto it = m_prefabDataCache.find(prefabName);
    if (it == m_prefabDataCache.end())
        return false; // データがなければ失敗

    // キャッシュされたJSONデータを取得
    const nlohmann::json& j = it->second;

    // JSONに位置情報があれば、対象オブジェクトの座標を上書き
    if (j.contains("position"))
    {
        auto pos = j["position"];
        obj->SetPosition(DirectX::SimpleMath::Vector3(pos[0], pos[1], pos[2]));
    }
    // JSONに回転情報があれば、対象オブジェクトの回転を上書き
    if (j.contains("rotation"))
    {
        auto rot = j["rotation"];
        obj->SetRotation(DirectX::SimpleMath::Vector3(rot[0], rot[1], rot[2]));
    }

    // コンポーネントの復元・上書き処理
    if (j.contains("components"))
    {
        // プレハブのJSONに記載されているコンポーネントをループ処理
        for (const auto& compJson : j["components"])
        {
            // 型名を取得
            std::string type = compJson["type"];

            bool found = false;
            // 既存オブジェクトに既にアタッチされている全コンポーネントと比較
            for (auto& existingComp : obj->GetAllComponents())
            {
                // 同じ型のコンポーネントが既にある場合
                if (std::string(existingComp->GetTypeName()) == type)
                {
                    // プレハブの値で既存コンポーネントのパラメータだけを上書き
                    existingComp->LoadFromJson(compJson);
                    found = true;
                    break;
                }
            }

            // まだ付いていないコンポーネントだった場合
            if (!found)
            {
                // 新規にコンポーネントを生成
                auto comp = CreateComponentByName(type);
                if (comp)
                {
                    // プレハブの設定を読み込む
                    comp->LoadFromJson(compJson);
                    comp->OnInstantiated(context);
                    // オブジェクトに適用する
                    obj->AddComponent(std::move(comp));
                }
            }
        }
    }

    // 子オブジェクトの再帰的復元と追加処理
    if (j.contains("children") && j["children"].is_array())
    {
        // 子オブジェクトの定義をループ
        for (const auto& childJson : j["children"])
        {
            // デシリアライズして子オブジェクトを生成
            auto childObj = GameObject::DeserializeFromJson(context, childJson);
            if (childObj)
            {
                // 既存オブジェクトの子要素にする
                obj->AddChild(std::shared_ptr<GameObject>(childObj.release()));
            }
        }
    }

    // オブジェクトにプレハブ名を紐づけ
    obj->SetPrefabName(prefabName);

    // 適用成功
    return true;
}