#pragma once
#include <Audio.h>
#include <memory>
#include <string>
#include <unordered_map>

// ゲームのBGMと効果音を管理するクラス
class AudioManager
{
public:
    // インスタンスの取得
    static AudioManager& GetInstance()
    {
        // シングルトンのインスタンスを返す
        static AudioManager instance;
        if (!instance.m_isInitialized)
        {
            instance.Initialize();
        }
        return instance;
    }

    // 毎フレームの更新処理
    void Update();

    // サスペンドと再開の処理
    void Suspend();
    void Resume();

    // BGMの再生と停止
    void PlayBGM(const std::wstring& filePath, float volume = 0.5f);
    void StopBGM();

    // 効果音の再生と停止
    void PlaySE(const std::wstring& filePath, float volume = 1.0f);
    void StopSE(const std::wstring& filePath);

    // マスターボリュームの設定
    void ApplyMasterVolume();

private:
    AudioManager();
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;           
    AudioManager& operator=(const AudioManager&) = delete;

    void Initialize();

    bool m_isInitialized;                                // 初期化済みフラグ
    std::unique_ptr<DirectX::AudioEngine> m_audioEngine; // オーディオエンジン

    std::shared_ptr<DirectX::SoundEffect> m_currentBGM;          // 現在のBGMサウンドエフェクト
    std::unique_ptr<DirectX::SoundEffectInstance> m_bgmInstance; // 現在のBGMインスタンス
    std::wstring m_currentBGMPath;                               // 現在のBGMファイルパス

    float m_currentBgmBaseVolume = 0.5f; // 現在のBGMベース音量

    std::unordered_map<std::wstring, std::shared_ptr<DirectX::SoundEffect>> m_soundEffects; // サウンドエフェクトマップ
    std::unordered_map<std::wstring, std::unique_ptr<DirectX::SoundEffectInstance>> m_seInstances; // SEインスタンスマップ
};