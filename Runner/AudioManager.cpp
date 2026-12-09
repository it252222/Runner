#include "pch.h"
#include "AudioManager.h"
#include "GameSettings.h"
#include <utility>

AudioManager::AudioManager()
{
    Initialize();
}

AudioManager::~AudioManager()
{
    // オーディオエンジンが存在する場合はサスペンドして解放する
    if (m_audioEngine)
        m_audioEngine->Suspend();
}

/**
 * @brief 初期化処理
 */
void AudioManager::Initialize()
{
    DirectX::AUDIO_ENGINE_FLAGS eflags = DirectX::AudioEngine_Default;
#ifdef _DEBUG
    eflags |= DirectX::AudioEngine_Debug;
#endif
    // オーディオエンジンを初期化
    m_audioEngine = std::make_unique<DirectX::AudioEngine>(eflags);
}

/**
 * @brief 更新処理
 */
void AudioManager::Update()
{
    // オーディオエンジンが初期化されていない場合は何もしない
    if (m_audioEngine)
    {
        // オーディオエンジンの更新を行い、エラーが発生した場合はログに出力する
        if (!m_audioEngine->Update())
        {
            // エラーが発生した場合リセットを試みる
            if (m_audioEngine->IsCriticalError())
            {
                m_audioEngine.reset();
            }
        }
    }
}

/**
 * @brief オーディオ処理のサスペンド
 */
void AudioManager::Suspend()
{
    // オーディオエンジンが初期化されていない場合は何もしない
    if (m_audioEngine)
        m_audioEngine->Suspend();
}

/**
 * @brief オーディオ処理のレジューム
 */
void AudioManager::Resume()
{
    // オーディオエンジンが初期化されていない場合は何もしない
    if (m_audioEngine)
        m_audioEngine->Resume();
}

/**
 * @brief BGMをループ再生する
 * @param filePath 音声ファイルのパス
 * @param volume ベースとなる音量
 */
void AudioManager::PlayBGM(const std::wstring& filePath, float volume)
{
    // オーディオエンジンが初期化されていない場合は何もしない
    if (!m_audioEngine)
        return;

    // すでに同じBGMが再生中であれば、音量を更新するだけで終了
    if (m_currentBGMPath == filePath && m_bgmInstance && m_bgmInstance->GetState() == DirectX::SoundState::PLAYING)
    {
        m_currentBgmBaseVolume = volume;
        m_bgmInstance->SetVolume(m_currentBgmBaseVolume * GameSettings::GetInstance().masterVolume);
        return;
    }

    // すでにBGMが再生中であれば停止する
    StopBGM();

    // 新しいBGMをロードして再生する
    try
    {
        // 既存のBGMインスタンスを解放
        m_currentBGM = std::make_shared<DirectX::SoundEffect>(m_audioEngine.get(), filePath.c_str());
        m_bgmInstance = m_currentBGM->CreateInstance();

        // BGMインスタンスが作成できた場合のみ再生
        if (m_bgmInstance)
        {
            m_currentBgmBaseVolume = volume;
            m_bgmInstance->SetVolume(m_currentBgmBaseVolume * GameSettings::GetInstance().masterVolume);
            m_bgmInstance->Play(true);
            m_currentBGMPath = filePath;
        }
    }
    // 例外が発生した場合は何もしない
    catch (...)
    {
    }
}

/**
 * @brief 再生中のBGMを停止します
 */
void AudioManager::StopBGM()
{
    // BGMインスタンスが存在する場合は停止して解放
    if (m_bgmInstance)
    {
        m_bgmInstance->Stop();
        m_bgmInstance.reset();
    }
    // BGMのリソースを解放
    m_currentBGM.reset();
    m_currentBGMPath.clear();
}

/**
 * @brief SEを単発再生します
 *
 * @param filePath 音声ファイルのパス
 * @param volume ベースとなる音量
 */
void AudioManager::PlaySE(const std::wstring& filePath, float volume)
{
    // オーディオエンジンが初期化されていない場合は何もしない
    if (!m_audioEngine)
        return;

    // すでに同じSEが再生中であれば、音量を更新するだけで終了
    try
    {
        // SEがまだロードされていない場合はロードする
        auto seIt = m_soundEffects.find(filePath);
        if (seIt == m_soundEffects.end())
        {
            auto soundEffect = std::make_shared<DirectX::SoundEffect>(m_audioEngine.get(), filePath.c_str());
            seIt = m_soundEffects.emplace(filePath, std::move(soundEffect)).first;
        }

        // 新しいSEインスタンスを作成して再生する
        auto instance = seIt->second->CreateInstance();
        if (instance)
        {
            instance->SetVolume(volume * GameSettings::GetInstance().masterVolume);
            instance->Play();

            // すでに同じSEが再生中であれば停止して差し替える
            auto instIt = m_seInstances.find(filePath);
            if (instIt != m_seInstances.end())
            {
                if (instIt->second)
                    instIt->second->Stop();
                instIt->second = std::move(instance);
            }
            else
            {
                m_seInstances.emplace(filePath, std::move(instance));
            }
        }
    }
    catch (...)
    {
    }
}

/**
 * @brief 指定した効果音の再生を停止します
 *
 * @param filePath 音声ファイルのパス
 */
void AudioManager::StopSE(const std::wstring& filePath)
{
    // 指定されたSEが再生中であれば停止して解放
    auto it = m_seInstances.find(filePath);
    if (it != m_seInstances.end())
    {
        // 再生中のSEインスタンスを停止
        if (it->second)
            it->second->Stop();
        m_seInstances.erase(it);
    }
}

/**
 * @brief マスター音量を現在再生中のBGMに反映させます
 */
void AudioManager::ApplyMasterVolume()
{
    // BGMが再生中であれば、マスター音量を反映
    if (m_bgmInstance)
    {
        m_bgmInstance->SetVolume(m_currentBgmBaseVolume * GameSettings::GetInstance().masterVolume);
    }
}