#pragma once

#include <chrono>

class FpsCounter
{
public:
    // Starts the first measurement window.
    FpsCounter();

    // Adds one frame's render time to the current measurement.
    void AddRenderTime(float milliseconds);

    // Counts a frame and refreshes the averages every half second.
    bool Tick();

    // Returns the measured frames per second.
    float GetFps() const;

    // Returns the average CPU render time in milliseconds.
    float GetRenderTimeMs() const;

private:
    using Clock = std::chrono::steady_clock;

    Clock::time_point m_windowStart;
    int m_frameCount = 0;
    float m_renderTimeSumMs = 0.0f;
    float m_fps = 0.0f;
    float m_renderTimeMs = 0.0f;
};
