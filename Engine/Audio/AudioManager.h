#pragma once

#include <SDL3/SDL_audio.h>
#include <string>

class AudioManager
{
public:
    // Creates a manager with no music loaded.
    AudioManager() = default;

    // Stops the music and releases the audio resources.
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    // Starts the SDL audio subsystem, false if it is not available.
    bool Initialize();

    // Loads a WAV file and opens a playback stream in its format, false on failure.
    bool LoadMusic(const std::string& path);

    // Queues the whole loaded music and starts playing it, false on failure.
    bool PlayMusic();

    // Pauses the music and remembers how far it had played.
    void PauseMusic();

    // Resumes the music from where it was paused.
    void ResumeMusic();

    // Stops the music and forgets its position.
    void StopMusic();

    // Stops the music, releases the stream and the buffer, and closes the audio subsystem.
    void Shutdown();

    // Returns how long the music has played, in milliseconds.
    double GetPlaybackTime() const;

    // Tells whether the music is playing and not paused.
    bool IsPlaying() const;

    // Tells whether the music is paused.
    bool IsPaused() const;

private:
    SDL_AudioStream* m_audioStream = nullptr;

    Uint8* m_audioBuffer = nullptr;
    Uint32 m_audioLength = 0;
    SDL_AudioSpec m_audioSpec{};

    Uint64 m_startTicks = 0;
    double m_pausedTimeMs = 0.0;
    bool m_initialized = false;
    bool m_started = false;
    bool m_paused = false;
    bool m_playing = false;
};