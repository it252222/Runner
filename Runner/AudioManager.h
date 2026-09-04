#pragma once
#include <Audio.h>
#include <memory>
#include <string>
#include <unordered_map>

/**
 * @brief ゲームのBGMと効果音を管理するシングルトンクラス
 */
class AudioManager
{
public:
    static AudioManager& GetInstance()
    {
        static AudioManager instance;
        if (!instance.m_isInitialized)
        {
            instance.Initialize();
        }
        return instance;
    }

    void Update();
    void Suspend();
    void Resume();

    void PlayBGM(const std::wstring& filePath, float volume = 0.5f);
    void StopBGM();

    void PlaySE(const std::wstring& filePath, float volume = 1.0f);
    void StopSE(const std::wstring& filePath);

    /**
     * @brief 設定で変更されたマスター音量を再生中のBGMに即時反映させます
     */
    void ApplyMasterVolume();

private:
    AudioManager();
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    void Initialize();

    bool m_isInitialized;
    std::unique_ptr<DirectX::AudioEngine> m_audioEngine;

    std::shared_ptr<DirectX::SoundEffect> m_currentBGM;
    std::unique_ptr<DirectX::SoundEffectInstance> m_bgmInstance;
    std::wstring m_currentBGMPath;

    float m_currentBgmBaseVolume = 0.5f;

    std::unordered_map<std::wstring, std::shared_ptr<DirectX::SoundEffect>> m_soundEffects;
    std::unordered_map<std::wstring, std::unique_ptr<DirectX::SoundEffectInstance>> m_seInstances;
};