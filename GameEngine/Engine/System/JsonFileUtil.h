#pragma once
#include <string>
#include <nlohmann/json.hpp>

// JSONファイルの読み書きだけを行う汎用ヘルパークラス（名前空間）
namespace JsonFileUtil
{
    // JSONファイルを読み込んで nlohmann::json オブジェクトに格納する
    bool LoadJson(const std::string& path, nlohmann::json& out);

    // nlohmann::json オブジェクトをJSONファイルとして保存する
    bool SaveJson(const std::string& path, const nlohmann::json& j, int indent = 4);
}