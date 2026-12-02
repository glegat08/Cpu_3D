#include "TerrainGenerator.h"
#include "Math/PerlinNoise.h"
#include "TerrainTasks.h"

#include <cmath>
#include <stdexcept>

namespace Settings
{
    template <typename T>
    void ValidateRange(T value, T minimum, T maximum, const char* message)
    {
        if (!std::isfinite(value) || value < minimum || value > maximum)
        {
            throw std::invalid_argument(message);
        }
    }

    void ValidateSettings(const TerrainSettings& settings)
    {
        ValidateRange(settings.cellsX, 1, 512, "cellsX must be between 1 and 512.");
        ValidateRange(settings.cellsZ, 1, 512, "cellsZ must be between 1 and 512.");
        ValidateRange(settings.cellSize, 0.001f, 100.0f, "cellSize must be finite and between 0.001 and 100.");
        ValidateRange(settings.heightScale, 0.0f, 10000.0f, "heightScale must be finite and between 0 and 10000.");
        ValidateRange(settings.octaves, 1, 12, "octaves must be between 1 and 12.");
        ValidateRange(settings.persistence, 0.0f, 1.0f, "persistence must be finite and between 0 and 1.");
        ValidateRange(settings.plateau, 0.0f, 1.0f, "plateau must be between 0 and 1.");
        ValidateRange(settings.lacunarity, 1.0f, 4.0f, "lacunarity must be finite and between 1 and 4.");

        if (!std::isfinite(settings.frequency) || settings.frequency <= 0.0f)
        {
            throw std::invalid_argument("frequency must be finite and positive.");
        }

        const float highestFrequency = settings.frequency * std::pow(settings.lacunarity, static_cast<float>(settings.octaves - 1));
        if (!std::isfinite(highestFrequency) || highestFrequency * settings.cellSize > 0.5f)
        {
            throw std::invalid_argument("Terrain noise is too detailed for the grid spacing.");
        }
    }
}

Mesh TerrainGenerator::Generate(const TerrainSettings& settings, ThreadPool* pool)
{
    Settings::ValidateSettings(settings);

    Mesh mesh;
    const int stride = settings.cellsX + 1;
    const size_t count = static_cast<size_t>(stride) * (settings.cellsZ + 1);

    mesh.positions.resize(count);
    mesh.uvs.resize(count);
    mesh.normals.assign(count, glm::vec3(0.0f));
    mesh.indices.reserve(static_cast<size_t>(settings.cellsX) * settings.cellsZ * 6);

    const PerlinNoise noise(settings.seed);

    TerrainTasks::For(static_cast<int>(count), pool, [&](int index)
    {
        const int z = index / stride;
        const int x = index % stride;

        const float worldX = (x - settings.cellsX * 0.5f) * settings.cellSize;
        const float worldZ = (z - settings.cellsZ * 0.5f) * settings.cellSize;

        const float noiseHeight = noise.Fbm(worldX * settings.frequency, worldZ * settings.frequency, settings.octaves, settings.persistence, settings.lacunarity);
        const float plateauHeight = glm::smoothstep(-0.12f, 0.12f, noiseHeight) * 0.3f - 0.15f;
        const float height = settings.heightScale * glm::mix(noiseHeight, plateauHeight, settings.plateau);

        mesh.positions[index] = glm::vec3(worldX, height, worldZ);
        mesh.uvs[index] = glm::vec2(static_cast<float>(x) / settings.cellsX, static_cast<float>(z) / settings.cellsZ);
    });

    ThermalErosion::Apply(mesh.positions, stride, settings.cellSize, settings.erosion, pool);

    for (int z = 0; z < settings.cellsZ; ++z)
    {
        for (int x = 0; x < settings.cellsX; ++x)
        {
            const uint32_t a = z * stride + x;
            const uint32_t b = a + 1;
            const uint32_t c = a + stride;
            const uint32_t d = c + 1;

            mesh.indices.insert(mesh.indices.end(), { a, c, b, b, c, d });
        }
    }

    TerrainTasks::For(static_cast<int>(count), pool, [&](int index)
    {
        const int x = index % stride;
        const int z = index / stride;
        glm::vec3 sum(0.0f);

        for (int row = std::max(0, z - 1); row <= std::min(z, settings.cellsZ - 1); ++row)
        {
            for (int column = std::max(0, x - 1); column <= std::min(x, settings.cellsX - 1); ++column)
            {
                const size_t first = (static_cast<size_t>(row) * settings.cellsX + column) * 6;
                for (size_t face = first; face < first + 6; face += 3)
                {
                    const uint32_t a = mesh.indices[face];
                    const uint32_t b = mesh.indices[face + 1];
                    const uint32_t c = mesh.indices[face + 2];

                    if (a == index || b == index || c == index)
                    {
                        sum += glm::cross(mesh.positions[b] - mesh.positions[a], mesh.positions[c] - mesh.positions[a]);
                    }
                }
            }
        }

        mesh.normals[index] = glm::normalize(sum);
    });

    return mesh;
}
