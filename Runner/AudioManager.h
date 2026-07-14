#pragma once
#include <Audio.h>
#include <memory>
#include <string>
#include <unordered_map>

// ゲーム全体で1つだけ存在する、音の管理クラス（シングルトンパターン）
class AudioManager
{
public:
    // どこからでもこの関数でアクセスできます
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

    // BGMの再生
    void PlayBGM(const std::wstring& filePath, float volume = 0.5f);
    void StopBGM();

    // 効果音(SE)の再生
    void PlaySE(const std::wstring& filePath, float volume = 1.0f);
    void StopSE(const std::wstring& filePath);

private:
    AudioManager();
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    void Initialize();

    bool m_isInitialized;
    std::unique_ptr<DirectX::AudioEngine> m_audioEngine;

    // BGM管理用
    std::shared_ptr<DirectX::SoundEffect> m_currentBGM;
    std::unique_ptr<DirectX::SoundEffectInstance> m_bgmInstance;
    std::wstring m_currentBGMPath;

    // SE管理用
    std::unordered_map<std::wstring, std::shared_ptr<DirectX::SoundEffect>> m_soundEffects;
    // 再生中のSEインスタンスを管理するマップを追加
    std::unordered_map<std::wstring, std::unique_ptr<DirectX::SoundEffectInstance>> m_seInstances;
};