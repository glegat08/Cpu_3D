#include "FlowRenderer.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>

// Returns the color of the animated, warped noise pattern at a position.
glm::vec3 FlowRenderer::Sample(const glm::vec2& p, double time) const
{
    const float t = static_cast<float>(std::sin(time * 0.03));
    const float s = static_cast<float>(std::cos(time * 0.023));
    const float u = static_cast<float>(std::sin(time * 0.037));
    const auto fbm = [this](const glm::vec2& point, int octaves)
    {
        return m_noise.Fbm(point.x, point.y, octaves, 0.5f, 2.0f) * 2.8f;
    };

    const glm::vec2 q(
        fbm(p + glm::vec2(t * 0.6f, s * 0.4f), 3),
        fbm(p + glm::vec2(5.2f + s * 0.5f, 1.3f - u * 0.4f), 3));

    const glm::vec2 r(
        fbm(p + 1.6f * q + glm::vec2(1.7f + u * 0.5f, 9.2f), 3),
        fbm(p + 1.6f * q + glm::vec2(8.3f, 2.8f + t * 0.6f), 3));

    const glm::vec2 warped = p + 1.6f * r;
    const float f = fbm(warped, 3);

    const float cloud = glm::smoothstep(-0.5f, 0.6f, f);
    const float ribbons = 0.5f + 0.5f * std::sin(12.0f * f + 3.0f * r.x);
    const float veins = glm::smoothstep(0.65f, 0.97f, ribbons);
    const float warm = glm::smoothstep(0.1f, 0.7f, q.x + r.y * 0.3f);

    glm::vec3 color = glm::mix(glm::vec3(0.015f, 0.055f, 0.055f), glm::vec3(0.38f, 0.57f, 0.47f), cloud);
    color = glm::mix(color, glm::vec3(0.55f, 0.44f, 0.28f), warm * 0.45f);
    color = glm::mix(color, glm::vec3(0.79f, 0.86f, 0.70f), veins * (0.15f + cloud * 0.55f));
    return glm::clamp(color, glm::vec3(0), glm::vec3(1));
}

// Uses the shared pool so both passes of the effect run on every render thread.
FlowRenderer::FlowRenderer(ThreadPool& pool)
    : m_pool(pool)
    , m_threadStats(pool.GetThreadCount())
{
}

// Evaluates animated domain warping row by row on all threads, then scales it to the framebuffer the same way.
void FlowRenderer::Render(Framebuffer& target, double time)
{
    const int width = std::min(target.GetWidth(), 240);
    const int height = std::max(1, static_cast<int>(static_cast<int64_t>(target.GetHeight()) * width / target.GetWidth()));
    m_colors.resize(static_cast<size_t>(width) * height);
    const float aspect = static_cast<float>(target.GetWidth()) / target.GetHeight();

    for (ThreadStats& stats : m_threadStats)
    {
        stats = ThreadStats();
    }

    const auto sampleRow = [&](int y, int thread)
    {
        const auto start = std::chrono::steady_clock::now();

        for (int x = 0; x < width; ++x)
        {
            const glm::vec2 p = glm::vec2((x + 0.5f) / width * aspect, (y + 0.5f) / height) * 2.3f;
            m_colors[static_cast<size_t>(y) * width + x] = Sample(p, time);
        }

        ThreadStats& stats = m_threadStats[thread];
        stats.coveredPixels += width;
        stats.busyMs += std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
    };

    const auto scaleRow = [&](int y, int thread)
    {
        const auto start = std::chrono::steady_clock::now();

        const float sy = glm::clamp((y + 0.5f) * height / target.GetHeight() - 0.5f, 0.0f, static_cast<float>(height - 1));
        const int y0 = static_cast<int>(sy);
        const int y1 = std::min(y0 + 1, height - 1);
        uint32_t* row = target.GetRow(y);

        for (int x = 0; x < target.GetWidth(); ++x)
        {
            const float sx = glm::clamp((x + 0.5f) * width / target.GetWidth() - 0.5f, 0.0f, static_cast<float>(width - 1));
            const int x0 = static_cast<int>(sx);
            const int x1 = std::min(x0 + 1, width - 1);

            const glm::vec3 top = glm::mix(m_colors[y0 * width + x0], m_colors[y0 * width + x1], sx - x0);
            const glm::vec3 bottom = glm::mix(m_colors[y1 * width + x0], m_colors[y1 * width + x1], sx - x0);
            const glm::vec3 color = glm::mix(top, bottom, sy - y0) * 255.0f + 0.5f;

            row[x] = Framebuffer::PackColor(static_cast<uint8_t>(color.r), static_cast<uint8_t>(color.g), static_cast<uint8_t>(color.b));
        }

        ThreadStats& stats = m_threadStats[thread];
        stats.shadedPixels += target.GetWidth();
        stats.busyMs += std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
    };

    m_pool.ParallelFor(height, std::cref(sampleRow));
    m_pool.ParallelFor(target.GetHeight(), std::cref(scaleRow));
}

const std::vector<ThreadStats>& FlowRenderer::GetThreadStats() const
{
    return m_threadStats;
}
