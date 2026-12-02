#pragma once

#include <cstdint>

class PerlinNoise
{
public:
    explicit PerlinNoise(uint32_t seed);

    float Sample(float x, float z) const;

    // Combines octoves and normalizes by their total amplitude
    float Fbm(float x, float z, int octaves, float persistence, float lacunarity) const;

private:
    uint32_t m_seed;
};
