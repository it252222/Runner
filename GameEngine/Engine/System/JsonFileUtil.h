#pragma once
#include <string>
#include <nlohmann/json.hpp>

// JSONファイルの読み書きだけを行う汎用ヘルパー
namespace JsonFileUtil
{
    bool LoadJson(const std::string& path, nlohmann::json& out);
    bool SaveJson(const std::string& path, const nlohmann::json& j, int indent = 4);
}