#include "AudioManager.h"

#include <SDL3/SDL.h>

// Stops the music and releases the audio resources.
AudioManager::~AudioManager()
{
    Shutdown();
}

// Starts the SDL audio subsystem, false if it is not available.
bool AudioManager::Initialize()
{
    if (m_initialized)
        return true;

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
    {
        SDL_Log("Audio initialization failed: %s", SDL_GetError());
        return false;
    }

    m_initialized = true;
    return true;
}

// Loads a WAV file and opens a playback stream in its format, false on failure.
bool AudioManager::LoadMusic(const std::string& path)
{
    if (!m_initialized)
        return false;

    StopMusic();

    if (m_audioStream)
    {
        SDL_DestroyAudioStream(m_audioStream);
        m_audioStream = nullptr;
    }

    if (m_audioBuffer)
    {
        SDL_free(m_audioBuffer);
        m_audioBuffer = nullptr;
    }

    m_audioLength = 0;

    if (!SDL_LoadWAV(
        path.c_str(),
        &m_audioSpec,
        &m_audioBuffer,
        &m_audioLength))
    {
        SDL_Log("Failed to load WAV '%s': %s", path.c_str(), SDL_GetError());
        return false;
    }

    m_audioStream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
        &m_audioSpec,
        nullptr,
        nullptr
    );

    if (!m_audioStream)
    {
        SDL_Log("Failed to open the audio device: %s", SDL_GetError());
        SDL_free(m_audioBuffer);
        m_audioBuffer = nullptr;
        m_audioLength = 0;
        return false;
    }

    return true;
}

// Queues the whole loaded music and starts playing it, false on failure.
bool AudioManager::PlayMusic()
{
    if (!m_audioStream || !m_audioBuffer || m_started)
        return false;

    if (!SDL_PutAudioStreamData(
        m_audioStream,
        m_audioBuffer,
        static_cast<int>(m_audioLength)))
    {
        SDL_Log("Failed to queue the music: %s", SDL_GetError());
        return false;
    }

    if (!SDL_FlushAudioStream(m_audioStream))
    {
        SDL_Log("Failed to flush the music: %s", SDL_GetError());
        SDL_ClearAudioStream(m_audioStream);
        return false;
    }

    m_startTicks = SDL_GetTicks();
    m_pausedTimeMs = 0.0;
    m_started = true;
    m_playing = true;
    m_paused = false;

    if (!SDL_ResumeAudioStreamDevice(m_audioStream))
    {
        SDL_Log("Failed to start the music: %s", SDL_GetError());
        m_started = false;
        m_playing = false;
        return false;
    }

    return true;
}

// Pauses the music and remembers how far it had played.
void AudioManager::PauseMusic()
{
    if (!m_audioStream || !m_playing || m_paused)
        return;

    m_pausedTimeMs = GetPlaybackTime();
    SDL_PauseAudioStreamDevice(m_audioStream);
    m_paused = true;
}

// Resumes the music from where it was paused.
void AudioManager::ResumeMusic()
{
    if (!m_audioStream || !m_playing || !m_paused)
        return;

    if (SDL_ResumeAudioStreamDevice(m_audioStream))
    {
        m_startTicks = SDL_GetTicks() - static_cast<Uint64>(m_pausedTimeMs);
        m_paused = false;
    }
}

// Stops the music and forgets its position.
void AudioManager::StopMusic()
{
    if (m_audioStream)
    {
        SDL_PauseAudioStreamDevice(m_audioStream);
        SDL_ClearAudioStream(m_audioStream);
    }

    m_startTicks = 0;
    m_pausedTimeMs = 0.0;
    m_started = false;
    m_playing = false;
    m_paused = false;
}

// Returns how long the music has played, in milliseconds.
double AudioManager::GetPlaybackTime() const
{
    if (!m_started)
        return 0.0;

    if (m_paused)
        return m_pausedTimeMs;

    return static_cast<double>(SDL_GetTicks() - m_startTicks);
}

// Tells whether the music is playing and not paused.
bool AudioManager::IsPlaying() const
{
    return m_playing && !m_paused;
}

// Tells whether the music is paused.
bool AudioManager::IsPaused() const
{
    return m_paused;
}

// Stops the music, releases the stream and the buffer, and closes the audio subsystem.
void AudioManager::Shutdown()
{
    StopMusic();

    if (m_audioStream)
    {
        SDL_DestroyAudioStream(m_audioStream);
        m_audioStream = nullptr;
    }

    if (m_audioBuffer)
    {
        SDL_free(m_audioBuffer);
        m_audioBuffer = nullptr;
    }

    m_audioLength = 0;

    if (m_initialized)
    {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        m_initialized = false;
    }
}