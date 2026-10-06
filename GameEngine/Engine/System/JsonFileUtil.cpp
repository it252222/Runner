#include "pch.h"
#include "JsonFileUtil.h"
#include <fstream>

namespace JsonFileUtil
{
    bool LoadJson(const std::string& path, nlohmann::json& out)
    {
        std::ifstream file(path);
        if (!file.is_open())
            return false;

        file >> out;
        return true;
    }

    bool SaveJson(const std::string& path, const nlohmann::json& j, int indent)
    {
        std::ofstream file(path);
        if (!file.is_open())
            return false;

        file << j.dump(indent);
        return true;
    }
}