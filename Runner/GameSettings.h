#pragma once

// ゲーム全体で共有する設定データを保持するシングルトンクラス
class GameSettings
{
public:
    static GameSettings& GetInstance()
    {
        static GameSettings instance;
        return instance;
    }

    float cameraSensitivity = 1.0f; // 視点感度倍率
    float masterVolume = 0.5f;      // マスター音量

private:
    GameSettings()
    {
    }
    ~GameSettings()
    {
    }
    GameSettings(const GameSettings&) = delete;
    GameSettings& operator=(const GameSettings&) = delete;
};