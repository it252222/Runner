#pragma once

/**
 * @brief ゲーム全体で共有する設定データを保持するシングルトンクラス
 */
class GameSettings
{
public:
    static GameSettings& GetInstance()
    {
        static GameSettings instance;
        return instance;
    }

    float cameraSensitivity = 1.0f; // 視点感度の倍率 (0.1 ~ 3.0)
    float masterVolume = 0.5f;      // マスター音量 (0.0 ~ 1.0)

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