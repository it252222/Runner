#include "pch.h"
#include "AudioManager.h"
#include "GameSettings.h"

using namespace DirectX;

AudioManager::AudioManager() : m_isInitialized(false)
{
}

/**
 * @brief デストラクタ
 */
AudioManager::~AudioManager()
{
    if (m_audioEngine)
        m_audioEngine->Suspend();
}

/**
 * @brief 初期化処理
 */
void AudioManager::Initialize()
{
    AUDIO_ENGINE_FLAGS eflags = AudioEngine_Default;
#ifdef _DEBUG
    eflags |= AudioEngine_Debug;
#endif

    m_audioEngine = std::make_unique<AudioEngine>(eflags);
    m_isInitialized = true;
}

/**
 * @brief 更新処理
 */
void AudioManager::Update()
{
    if (m_audioEngine)
    {
        if (!m_audioEngine->Update())
        {
            if (m_audioEngine->IsCriticalError())
            {
            }
        }
    }
}

/**
 * @brief オーディオ処理のサスペンド
 */
void AudioManager::Suspend()
{
    if (m_audioEngine)
        m_audioEngine->Suspend();
}

/**
 * @brief オーディオ処理のレジューム
 */
void AudioManager::Resume()
{
    if (m_audioEngine)
        m_audioEngine->Resume();
}

/**
 * @brief BGMをループ再生します
 * @param filePath 音声ファイルのパス
 * @param volume ベースとなる音量
 */
void AudioManager::PlayBGM(const std::wstring& filePath, float volume)
{
    if (!m_audioEngine)
        return;

    if (m_currentBGMPath == filePath && m_bgmInstance && m_bgmInstance->GetState() == SoundState::PLAYING)
    {
        m_currentBgmBaseVolume = volume;
        m_bgmInstance->SetVolume(m_currentBgmBaseVolume * GameSettings::GetInstance().masterVolume);
        return;
    }

    StopBGM();

    try
    {
        m_currentBGM = std::make_shared<SoundEffect>(m_audioEngine.get(), filePath.c_str());
        m_bgmInstance = m_currentBGM->CreateInstance();

        if (m_bgmInstance)
        {
            m_currentBgmBaseVolume = volume;
            m_bgmInstance->SetVolume(m_currentBgmBaseVolume * GameSettings::GetInstance().masterVolume);
            m_bgmInstance->Play(true);
            m_currentBGMPath = filePath;
        }
    }
    catch (...)
    {
    }
}

/**
 * @brief 再生中のBGMを停止します
 */
void AudioManager::StopBGM()
{
    if (m_bgmInstance)
    {
        m_bgmInstance->Stop();
        m_bgmInstance.reset();
    }
    m_currentBGM.reset();
    m_currentBGMPath = L"";
}

/**
 * @brief SEを単発再生します
 * 
 * @param filePath 音声ファイルのパス
 * @param volume ベースとなる音量
 */
void AudioManager::PlaySE(const std::wstring& filePath, float volume)
{
    if (!m_audioEngine)
        return;

    try
    {
        if (m_soundEffects.find(filePath) == m_soundEffects.end())
        {
            m_soundEffects[filePath] = std::make_shared<DirectX::SoundEffect>(m_audioEngine.get(), filePath.c_str());
        }

        StopSE(filePath);

        auto instance = m_soundEffects[filePath]->CreateInstance();
        if (instance)
        {
            instance->SetVolume(volume * GameSettings::GetInstance().masterVolume);
            instance->Play();
            m_seInstances[filePath] = std::move(instance);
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
    auto it = m_seInstances.find(filePath);
    if (it != m_seInstances.end())
    {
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
    if (m_bgmInstance)
    {
        m_bgmInstance->SetVolume(m_currentBgmBaseVolume * GameSettings::GetInstance().masterVolume);
    }
}