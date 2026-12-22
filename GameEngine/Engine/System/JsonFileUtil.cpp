#include "pch.h"
#include "JsonFileUtil.h"
#include <fstream>
#include <iomanip>

namespace JsonFileUtil
{
    /*
     * @brief JSONファイルを読み込んでjsonオブジェクトに格納する
     *
     * @param path 読み込むファイルのパス
     * @param out 読み込んだ結果を格納するJSONオブジェクト
     *
     * @return 読み込みに成功した場合はtrue、失敗した場合はfalse
     */
    bool LoadJson(const std::string& path, nlohmann::json& out)
    {
        // 指定されたパスでファイル入力ストリームを開く
        std::ifstream file(path);

        // ファイルが開けなかった場合False
        if (!file.is_open())
            return false;

        // ファイルストリームからJSONオブジェクトに直接読み込み
        nlohmann::json parsed = nlohmann::json::parse(file, nullptr, false);
        if (parsed.is_discarded())
            return false;

        out = std::move(parsed);

        // 読み込み成功
        return true;
    }

    /*
     * @brief nlohmann::json オブジェクトをJSONファイルとして保存する
     *
     * @param path 保存するファイルのパス
     * @param j 保存するJSONデータ
     * @param indent インデントのスペース数
     *
     * @return 保存に成功した場合はtrue、失敗した場合はfalse
     */
    bool SaveJson(const std::string& path, const nlohmann::json& j, int indent)
    {
        // 指定されたパスでファイル出力ストリームを開く
        std::ofstream file(path);

        // ファイルが開けなかった場合は書き込み失敗
        if (!file.is_open())
            return false;

        // JSONデータを見やすくし、ファイルに書き出す
        file << std::setw(indent) << j << '\n';
        file.flush();

        // 書き込みエラーが発生していないか確認
        if (!file.good())
            return false;

        // 保存成功
        return true;
    }
}