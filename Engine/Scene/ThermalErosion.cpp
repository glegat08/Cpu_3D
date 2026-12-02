#include "ThermalErosion.h"
#include "TerrainTasks.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

void ThermalErosion::Apply(std::vector<glm::vec3>& positions, int columns, float cellSize, const ThermalErosionSettings& settings, ThreadPool* pool)
{
    if (columns < 1 || positions.empty() || positions.size() % columns != 0 || !std::isfinite(cellSize) || cellSize <= 0.0f)
    {
        throw std::invalid_argument("invalid erosion grid");
    }

    if (settings.iterations < 0 || settings.iterations > 100 || !std::isfinite(settings.strength) || settings.strength < 0.0f || settings.strength > 1.0f || !std::isfinite(settings.talusSlope) || settings.talusSlope < 0.0f || settings.talusSlope > 4.0f)
    {
        throw std::invalid_argument("invalid thermal erosion setting");
    }

    if (settings.iterations == 0 || settings.strength == 0.0f)
    {
        return;
    }

    const size_t stride = static_cast<size_t>(columns);
    const float threshold = settings.talusSlope * cellSize;
    const float rate = settings.strength * 0.25f;

    std::vector<float> current(positions.size());
    std::vector<float> next(positions.size());

    for (size_t i = 0; i < positions.size(); ++i)
    {
        current[i] = positions[i].y;
    }

    for (int iteration = 0; iteration < settings.iterations; ++iteration)
    {
        TerrainTasks::For(static_cast<int>(positions.size()), pool, [&](int index)
        {
            const size_t i = static_cast<size_t>(index);
            float change = 0.0f;
            const auto receive = [&](size_t neighbor)
            {
                const float difference = current[neighbor] - current[i];
                const float excess = std::fabs(difference) - threshold;
                if (excess > 0.0f)
                {
                    change += std::copysign(excess * rate, difference);
                }
            };

            if (i >= stride)
            {
                receive(i - stride);
            }
            
            if (i % stride > 0)
            {
                receive(i - 1);
            }

            if (i % stride + 1 < stride)
            {
                receive(i + 1);
            }

            if (i + stride < positions.size())
            {
                receive(i + stride);
            }

            next[i] = current[i] + change;
        });

        current.swap(next);
    }

    for (size_t i = 0; i < positions.size(); ++i)
    {
        positions[i].y = current[i];
    }
}
