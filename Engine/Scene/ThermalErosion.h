#pragma once

#include <glm/glm.hpp>
#include <vector>

struct ThermalErosionSettings
{
    int iterations = 0;

    float strength = 0.5f;
    float talusSlope = 0.7f;
};

class ThreadPool;

class ThermalErosion
{
public:
    static void Apply(std::vector<glm::vec3>& positions, int columns, float cellSize,
        const ThermalErosionSettings& settings, ThreadPool* pool = nullptr);
};
