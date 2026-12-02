#include "PerlinNoise.h"

#include <cmath>
#include <stdexcept>

namespace
{
    uint32_t Hash(int x, int z, uint32_t seed)
    {
        uint32_t value = static_cast<uint32_t>(x) * 0x8da6b343u ^ static_cast<uint32_t>(z) * 0xd8163841u ^ seed;
        value ^= value >> 16;
        value *= 0x7feb352du;
        value ^= value >> 15;
        value *= 0x846ca68bu;
        return value ^ (value >> 16);
    }

    float Gradient(uint32_t hash, float x, float z)
    {
        constexpr float diagonal = 0.70710678f;
        const float gradients[8][2] = {
            { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 },
            { diagonal, diagonal }, { -diagonal, diagonal },
            { diagonal, -diagonal }, { -diagonal, -diagonal }
        };
        return gradients[hash & 7][0] * x + gradients[hash & 7][1] * z;
    }

    float Fade(float t)
    {
        return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
    }

    float Lerp(float a, float b, float t)
    {
        return a + (b - a) * t;
    }
}

PerlinNoise::PerlinNoise(uint32_t seed)
    : m_seed(seed)
{
}

// Samples four gradient dot products and blends them smoothly.
float PerlinNoise::Sample(float x, float z) const
{
    if (!std::isfinite(x) || !std::isfinite(z) || std::fabs(x) > 1000000.0f || std::fabs(z) > 1000000.0f)
    {
        throw std::invalid_argument("Perlin coordinates must be finite and with in the supported range.");
    }

    const int ix = static_cast<int>(std::floor(x));
    const int iz = static_cast<int>(std::floor(z));

    const float fx = x - ix;
    const float fz = z - iz;

    const float u = Fade(fx);
    const float v = Fade(fz);

    const float bottom = Lerp(Gradient(Hash(ix, iz, m_seed), fx, fz), Gradient(Hash(ix + 1, iz, m_seed), fx - 1.0f, fz), u);
    const float top = Lerp(Gradient(Hash(ix, iz + 1, m_seed), fx, fz - 1.0f), Gradient(Hash(ix + 1, iz + 1, m_seed), fx - 1.0f, fz - 1.0f), u);

    return Lerp(bottom, top, v) * 0.70710678f;
}

float PerlinNoise::Fbm(float x, float z, int octaves, float persistence, float lacunarity) const
{
    if (octaves < 1 || octaves > 12 || !std::isfinite(persistence) || persistence < 0.0f || persistence > 1.0f
        || !std::isfinite(lacunarity) || lacunarity < 1.0f || lacunarity > 4.0f)
    {
        throw std::invalid_argument("Invalid fBm setings.");
    }

    float value = 0.0f;
    float weight = 1.0f;
    float totalWeight = 0.0f;

    for (int octave = 0; octave < octaves; ++octave)
    {
        value += Sample(x, z) * weight;
        totalWeight += weight;
        weight *= persistence;
        x *= lacunarity;
        z *= lacunarity;
    }

    return totalWeight > 0.0f ? value / totalWeight : 0.0f;
}
