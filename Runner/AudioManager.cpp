#include "pch.h"
#include "AudioManager.h"

using namespace DirectX;

AudioManager::AudioManager() : m_isInitialized(false)
{
}

AudioManager::~AudioManager()
{
    if (m_audioEngine)
    {
        m_audioEngine->Suspend();
    }
}

void AudioManager::Initialize()
{
    AUDIO_ENGINE_FLAGS eflags = AudioEngine_Default;
#ifdef _DEBUG
    eflags |= AudioEngine_Debug;
#endif

    m_audioEngine = std::make_unique<AudioEngine>(eflags);
    m_isInitialized = true;
}

void AudioManager::Update()
{
    if (m_audioEngine)
    {
        if (!m_audioEngine->Update())
        {
            // オーディオデバイスがロストした場合のリカバリ
            if (m_audioEngine->IsCriticalError())
            {
            }
        }
    }
}

void AudioManager::Suspend()
{
    if (m_audioEngine)
        m_audioEngine->Suspend();
}

void AudioManager::Resume()
{
    if (m_audioEngine)
        m_audioEngine->Resume();
}

/**
 * @brief BGMをループ再生します。シーンをまたいでも曲が同じなら途切れません。
 */
void AudioManager::PlayBGM(const std::wstring& filePath, float volume)
{
    if (!m_audioEngine)
        return;

    // 既に全く同じ曲が再生中であれば、無視する
    if (m_currentBGMPath == filePath && m_bgmInstance && m_bgmInstance->GetState() == SoundState::PLAYING)
    {
        return;
    }

    // 違う曲なら、いま鳴っているBGMを止める
    StopBGM();

    try
    {
        // 新しいBGMを読み込んでループ再生
        m_currentBGM = std::make_shared<SoundEffect>(m_audioEngine.get(), filePath.c_str());
        m_bgmInstance = m_currentBGM->CreateInstance();

        if (m_bgmInstance)
        {
            m_bgmInstance->SetVolume(volume);
            m_bgmInstance->Play(true); // true にするとループ再生
            m_currentBGMPath = filePath;
        }
    }
    catch (...)
    {
        // ファイルが見つからない等のエラー時は何もしない
    }
}

/**
 * @brief BGMを停止します。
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
 * @brief 効果音を再生します。
 */
void AudioManager::PlaySE(const std::wstring& filePath, float volume)
{
    if (!m_audioEngine)
        return;

    try
    {
        // サウンドデータ自体が読み込まれていなければ読み込む
        if (m_soundEffects.find(filePath) == m_soundEffects.end())
        {
            m_soundEffects[filePath] = std::make_shared<DirectX::SoundEffect>(m_audioEngine.get(), filePath.c_str());
        }

        // もし同じパスで再生中のSEがあれば、まず停止・破棄する
        StopSE(filePath);

        // インスタンスを作成して再生する
        auto instance = m_soundEffects[filePath]->CreateInstance();
        if (instance)
        {
            instance->SetVolume(volume);
            instance->Play(); 

            // マップに保存しておく
            m_seInstances[filePath] = std::move(instance);
        }
    }
    catch (...)
    { /* エラー処理 */
    }
}

void AudioManager::StopSE(const std::wstring& filePath)
{
    // マップから該当するインスタンスを探して停止・削除する
    auto it = m_seInstances.find(filePath);
    if (it != m_seInstances.end())
    {
        if (it->second)
        {
            it->second->Stop(); // 再生停止
        }
        m_seInstances.erase(it); // マップから削除
    }
}