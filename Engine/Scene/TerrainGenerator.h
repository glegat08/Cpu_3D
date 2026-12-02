#pragma once

#include "Mesh.h"
#include "ThermalErosion.h"

struct TerrainSettings
{
    int cellsX = 32;
    int cellsZ = 32;

    float cellSize = 1.0f;
    float heightScale = 8.0f;
    float frequency = 0.06f;

    int octaves = 4;

    float persistence = 0.5f;
    float lacunarity = 2.0f;
    float plateau = 0.0f;

    uint32_t seed = 42;
    ThermalErosionSettings erosion;
};

class ThreadPool;

class TerrainGenerator
{
public:
    static Mesh Generate(const TerrainSettings& settings, ThreadPool* pool = nullptr);
};
