
#include "Texture.h"

#include <glm/glm.hpp>
#include <cmath>
#include <algorithm>
#include <cstddef>

namespace
{
    constexpr int WEIGHT_BITS = 8;
    constexpr uint32_t WEIGHT_ONE = 1u << WEIGHT_BITS;
    constexpr uint32_t RED_BLUE_MASK = 0x00FF00FFu;
    constexpr uint32_t ALPHA_GREEN_MASK = 0xFF00FF00u;
    constexpr uint32_t ROUND_HALF = 0x00800080u;

    // Converts a blend factor between 0 and 1 to an integer weight between 0 and WEIGHT_ONE.
    uint32_t ToWeight(float t)
    {
        return static_cast<uint32_t>(t * WEIGHT_ONE + 0.5f);
    }

    // Blends two ARGB colors by an integer weight, two channels per multiplication.
    uint32_t Lerp(uint32_t a, uint32_t b, uint32_t weight)
    {
        const uint32_t inverse = WEIGHT_ONE - weight;
        const uint32_t redBlue = (((a & RED_BLUE_MASK) * inverse + (b & RED_BLUE_MASK) * weight + ROUND_HALF) >> WEIGHT_BITS) & RED_BLUE_MASK;
        const uint32_t alphaGreen = (((a >> 8) & RED_BLUE_MASK) * inverse + ((b >> 8) & RED_BLUE_MASK) * weight + ROUND_HALF) & ALPHA_GREEN_MASK;
        return redBlue | alphaGreen;
    }

    uint32_t ReadPixel(const MipLevel& mip, int x, int y)
    {
        x = glm::clamp(x, 0, mip.width - 1);
        y = glm::clamp(y, 0, mip.height - 1);
        return mip.pixels[static_cast<size_t>(y) * mip.width + x];
    }

    // Blends the four texels around (u, v) in one mip level.
    uint32_t BilinearSample(const MipLevel& mip, float u, float v)
    {
        u = glm::clamp(u, 0.0f, 1.0f);
        v = glm::clamp(v, 0.0f, 1.0f);

        const float fx = u * (mip.width - 1);
        const float fy = (1.0f - v) * (mip.height - 1);

        const int x0 = glm::clamp(static_cast<int>(fx), 0, mip.width - 1);
        const int y0 = glm::clamp(static_cast<int>(fy), 0, mip.height - 1);
        const int x1 = glm::min(x0 + 1, mip.width - 1);
        const int y1 = glm::min(y0 + 1, mip.height - 1);

        const uint32_t* row0 = mip.pixels.data() + static_cast<size_t>(y0) * mip.width;
        const uint32_t* row1 = mip.pixels.data() + static_cast<size_t>(y1) * mip.width;

        const uint32_t weightX = ToWeight(fx - static_cast<float>(x0));
        const uint32_t weightY = ToWeight(fy - static_cast<float>(y0));

        const uint32_t top = Lerp(row0[x0], row0[x1], weightX);
        const uint32_t bottom = Lerp(row1[x0], row1[x1], weightX);
        return Lerp(top, bottom, weightY);
    }

    // Samples the two mip levels around lod and blends them by its fractional part.
    uint32_t TrilinearSample(const std::vector<MipLevel>& mipmaps, float u, float v, float lod)
    {
        const int maxLevel = static_cast<int>(mipmaps.size()) - 1;
        lod = glm::clamp(lod, 0.0f, static_cast<float>(maxLevel));

        const int level = glm::clamp(static_cast<int>(lod), 0, maxLevel);
        const uint32_t weight = ToWeight(lod - static_cast<float>(level));
        const uint32_t color = BilinearSample(mipmaps[level], u, v);

        if (level == maxLevel || weight == 0)
            return color;

        return Lerp(color, BilinearSample(mipmaps[level + 1], u, v), weight);
    }

    float CalculateLod(int width, int height, float dudx, float dvdx, float dudy, float dvdy, int maxLevel)
    {
        const float dx2 =
            dudx * dudx * width * width +
            dvdx * dvdx * height * height;

        const float dy2 =
            dudy * dudy * width * width +
            dvdy * dvdy * height * height;

        const float rho2 = glm::max(dx2, dy2);

        //log2(sqrt(rho2)) = 0.5 * log2(rho2).
        float lod = 0.5f * std::log2(glm::max(rho2, 1e-8f));

        return glm::clamp(lod, 0.0f, static_cast<float>(maxLevel));
    }
}

// Builds every smaller mip level from level 0.
void Texture::GenerateMipmaps()
{
    if (mipmaps.empty())
        return;

    const MipLevel& base = mipmaps.front();
    if (base.width <= 0 || base.height <= 0 || base.pixels.size() != static_cast<size_t>(base.width) * base.height)
    {
        mipmaps.clear();
        return;
    }

    mipmaps.resize(1);

    while (mipmaps.back().width > 1 || mipmaps.back().height > 1)
    {
        const MipLevel& previous = mipmaps.back();

        MipLevel next;
        next.width = glm::max(1, (previous.width + 1) / 2);
        next.height = glm::max(1, (previous.height + 1) / 2);
        next.pixels.resize(static_cast<size_t>(next.width) * static_cast<size_t>(next.height));

        for (int y = 0; y < next.height; ++y)
        {
            for (int x = 0; x < next.width; ++x)
            {
                const int sx = x * 2;
                const int sy = y * 2;

                const uint32_t colors[4] = 
                {
                    ReadPixel(previous, sx, sy),
                    ReadPixel(previous, sx + 1, sy),
                    ReadPixel(previous, sx, sy + 1),
                    ReadPixel(previous, sx + 1, sy + 1)
                };

                uint32_t result = 0;

                for (int shift = 0; shift < 32; shift += 8)
                {
                    unsigned int sum = 0;
                    unsigned int count = 0;

                    for (int oy = 0; oy < 2; ++oy)
                    {
                        for (int ox = 0; ox < 2; ++ox)
                        {
                            const int px = sx + ox;
                            const int py = sy + oy;

                            if (px < previous.width && py < previous.height)
                            {
                                sum += (colors[oy * 2 + ox] >> shift) & 255u;
                                ++count;
                            }
                        }
                    }

                    const uint32_t channel = (sum + count / 2) / count;
                    result |= (channel & 255u) << shift;
                }
                next.pixels[static_cast<size_t>(y) * next.width + x] = result;
            }
        }
        mipmaps.push_back(std::move(next));
    }
}

// Samples with trilinear filtering, choosing the level of detail from the UV derivatives.
uint32_t Texture::Sample(float u, float v, float dudx, float dvdx, float dudy, float dvdy) const
{
    if (mipmaps.empty())
        return 0xFFFFFFFF;

    const float lod = CalculateLod( width, height, dudx, dvdx, dudy, dvdy, static_cast<int>(mipmaps.size()) - 1);

    return Sample(u, v, lod);
}

// Samples with trilinear filtering at the given level of detail.
uint32_t Texture::Sample(float u, float v, float lod) const
{
    if (mipmaps.empty())
        return 0xFFFFFFFF;

    return TrilinearSample(mipmaps, u, v, lod);
}

// Averages several trilinear samples along the longest axis of the pixel footprint.
uint32_t Texture::SampleAnisotropic(float u, float v, glm::vec2 uvDx, glm::vec2 uvDy, int maxSamples) const
{
    if (mipmaps.empty())
        return 0xFFFFFFFF;

    maxSamples = glm::clamp(maxSamples, 1, 8);

    const float texWidth = static_cast<float>(width);
    const float texHeight = static_cast<float>(height);

	//Convert UV derivatives to texture space
    const glm::vec2 dx(
        uvDx.x * texWidth,
        uvDx.y * texHeight
    );

    const glm::vec2 dy(
        uvDy.x * texWidth,
        uvDy.y * texHeight
    );

    const float lenX = glm::length(dx);
    const float lenY = glm::length(dy);

	//Find the major and minor axes of the footprint
    glm::vec2 majorUV = uvDx;
    float major = lenX;
    float minor = lenY;

    if (lenY > lenX)
    {
        majorUV = uvDy;
        major = lenY;
        minor = lenX;
    }

	//No anisotropic filtering needed if the footprint is very small
    if (major < 1e-6f)
        return Sample(u, v, 0.0f);

    if (major <= minor * 1.5f)
    {
        const float lod = std::log2(glm::max(major, 1.0f));
        return Sample(u, v, lod);
    }

	//Find the number of samples to take along the major axis, up to maxSamples
    int samples = 1;

    if (minor > 1e-6f)
    {
        const float ratio = major / minor;

        while (samples < maxSamples && samples < ratio)
            samples *= 2;
    }
    else
    {
        samples = maxSamples;
    }

    samples = glm::min(samples, maxSamples);

	//LOD is based on the minor axis length, which determines the appropriate mipmap level to sample from.
    float lod = std::log2(glm::max(minor, 1.0f));

    const int maxLevel = static_cast<int>(mipmaps.size()) - 1;

    lod = glm::clamp(lod, 0.0f, static_cast<float>(maxLevel));

	//The final color is computed by averaging the samples taken along the major axis.
    uint32_t sumA = 0;
    uint32_t sumR = 0;
    uint32_t sumG = 0;
    uint32_t sumB = 0;

    for (int i = 0; i < samples; ++i)
    {
        const float offset = (static_cast<float>(i) + 0.5f) / samples - 0.5f;

        const float sampleU = u + majorUV.x * offset;
        const float sampleV = v + majorUV.y * offset;

        const uint32_t color = Sample(sampleU, sampleV, lod);

        sumB += (color >> 0) & 0xFFu;
        sumG += (color >> 8) & 0xFFu;
        sumR += (color >> 16) & 0xFFu;
        sumA += (color >> 24) & 0xFFu;
    }

    const uint32_t divisor = static_cast<uint32_t>(samples);

    const uint32_t b = (sumB + divisor / 2) / divisor;
    const uint32_t g = (sumG + divisor / 2) / divisor;
    const uint32_t r = (sumR + divisor / 2) / divisor;
    const uint32_t a = (sumA + divisor / 2) / divisor;

    return (a << 24) | (r << 16) | (g << 8) | b;
}