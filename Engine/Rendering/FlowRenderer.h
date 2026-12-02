#pragma once

#include "Framebuffer.h"
#include "Math/PerlinNoise.h"
#include "ThreadPool.h"
#include "ThreadStats.h"
#include <glm/glm.hpp>
#include <vector>

class FlowRenderer
{
public:
    // Uses the shared pool so both passes of the effect run on every render thread.
    explicit FlowRenderer(ThreadPool& pool);

    // Evaluates animated domain warping row by row on all threads, then scales it to the framebuffer the same way.
    void Render(Framebuffer& target, double time);

    // Returns the counters of each render thread for the last rendered frame.
    const std::vector<ThreadStats>& GetThreadStats() const;

private:
    // Returns the color of the animated, warped noise pattern at a position.
    glm::vec3 Sample(const glm::vec2& position, double time) const;

    ThreadPool& m_pool;
    PerlinNoise m_noise{ 42 };
    std::vector<glm::vec3> m_colors;
    std::vector<ThreadStats> m_threadStats;
};
