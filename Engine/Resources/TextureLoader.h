#pragma once
#include "Texture.h"

class TextureLoader
{
public:
    // Loads a BMP into level 0 of the texture as ARGB8888, then builds the smaller mip levels.
    static bool Load(const std::string& path, Texture& texture);

    // Releases the pixel memory of every mip level and resets the size.
    static void Unload(Texture& texture);
};