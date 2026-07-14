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
            // イヤホンが抜かれた等でオーディオデバイスがロストした場合のリカバリ
            if (m_audioEngine->IsCriticalError())
            {
                // 必要であればここでデバイス再確保の処理などを書きます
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

    // ★ ここが超重要！
    // 既に全く同じ曲が再生中であれば、新しく再生し直さずにそのまま流し続ける（無視する）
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
 * @brief 効果音(SE)を1回だけ再生します。
 */
void AudioManager::PlaySE(const std::wstring& filePath, float volume)
{
    if (!m_audioEngine)
        return;

    try
    {
        // キャッシュにまだ読み込まれていなければ、読み込んで保存する
        if (m_soundEffects.find(filePath) == m_soundEffects.end())
        {
            m_soundEffects[filePath] = std::make_shared<SoundEffect>(m_audioEngine.get(), filePath.c_str());
        }

        // 再生する
        if (m_soundEffects[filePath])
        {
            m_soundEffects[filePath]->Play(volume, 0.0f, 0.0f);
        }
    }
    catch (...)
    {
       
    }
}