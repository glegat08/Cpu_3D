#pragma once
#include <string>
#include <vector>
#include <cstdint>

class Framebuffer;

class GIFPlayer
{
public:
    GIFPlayer() = default;
    ~GIFPlayer();

    GIFPlayer(const GIFPlayer&) = delete;
    GIFPlayer& operator=(const GIFPlayer&) = delete;

    bool Load(const std::string& path);

    void Update(float deltaTime);
    void Render(Framebuffer& framebuffer);

    void Play();
    void Stop();

private:
    struct Frame
    {
        std::vector<uint32_t> pixels;
        float duration = 0.1f;
    };

    std::vector<Frame> m_frames;

    int m_width = 0;
    int m_height = 0;

    int m_currentFrame = 0;
    float m_elapsedTime = 0.0f;
    bool m_isPlaying = false;
};