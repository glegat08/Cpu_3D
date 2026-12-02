#pragma once
#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <vector>

struct MipLevel
{
    int width = 0;
    int height = 0;

	//ARGB8888 pixels, stored in row-major order.
    std::vector<uint32_t> pixels;
};

struct Texture
{
    std::string path;

    int width = 0;
    int height = 0;
    int channels = 0;

	//level 0 is the original texture, level 1 is half size, and so on.
    std::vector<MipLevel> mipmaps;

    // Builds every smaller mip level from level 0.
    void GenerateMipmaps();

    // Samples with trilinear filtering, choosing the level of detail from the UV derivatives.
    uint32_t Sample(
        float u,
        float v,
        float dudx,
        float dvdx,
        float dudy,
        float dvdy) const;

    // Samples with trilinear filtering at the given level of detail.
	uint32_t Sample(
        float u,
        float v,
        float lod) const;

    // Averages several trilinear samples along the longest axis of the pixel footprint.
	uint32_t SampleAnisotropic(
        float u,
        float v,
        glm::vec2 uvDx,
        glm::vec2 uvDy,
        int maxSamples) const;
};