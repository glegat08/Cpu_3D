#include "FpsCounter.h"

namespace
{
    constexpr float REFRESH_INTERVAL_SECONDS = 0.5f;
}

// Starts the first measurement window.
FpsCounter::FpsCounter()
    : m_windowStart(Clock::now())
{
}

// Adds one frame's render time to the current measurement.
void FpsCounter::AddRenderTime(float milliseconds)
{
    m_renderTimeSumMs += milliseconds;
}

// Counts a frame and refreshes the averages every half second.
bool FpsCounter::Tick()
{
    ++m_frameCount;

    const Clock::time_point now = Clock::now();
    const float elapsed = std::chrono::duration<float>(now - m_windowStart).count();

    if (elapsed < REFRESH_INTERVAL_SECONDS)
        return false;

    m_fps = static_cast<float>(m_frameCount) / elapsed;
    m_renderTimeMs = m_renderTimeSumMs / static_cast<float>(m_frameCount);
    m_frameCount = 0;
    m_renderTimeSumMs = 0.0f;
    m_windowStart = now;
    return true;
}

// Returns the measured frames per second.
float FpsCounter::GetFps() const
{
    return m_fps;
}

// Returns the average CPU render time in milliseconds.
float FpsCounter::GetRenderTimeMs() const
{
    return m_renderTimeMs;
}
