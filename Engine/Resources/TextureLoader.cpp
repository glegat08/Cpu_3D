#include "TextureLoader.h"

#include <SDL3/SDL.h>
#include <cstring>
#include <new>

// Loads a BMP into level 0 of the texture as ARGB8888, then builds the smaller mip levels.
bool TextureLoader::Load(const std::string& path, Texture& texture)
{
    SDL_Surface* loaded = SDL_LoadBMP(path.c_str());

    if (!loaded)
    {
        SDL_Log("Loading error BMP: %s", SDL_GetError());
        return false;
    }

    SDL_Surface* surface =
        SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_ARGB8888);

    SDL_DestroySurface(loaded);

    if (!surface)
    {
        SDL_Log("Loading error conversion: %s", SDL_GetError());
        return false;
    }

    const int width = surface->w;
    const int height = surface->h;

    if (SDL_MUSTLOCK(surface) && !SDL_LockSurface(surface))
    {
        SDL_Log("Surface lock error: %s", SDL_GetError());
        SDL_DestroySurface(surface);
        return false;
    }

    MipLevel base;
    base.width = width;
    base.height = height;

    try
    {
        base.pixels.resize(static_cast<size_t>(width) * height);
    }
    catch (const std::bad_alloc&)
    {
        SDL_Log("Not enough memory to load texture: %s", path.c_str());

        if (SDL_MUSTLOCK(surface))
            SDL_UnlockSurface(surface);

        SDL_DestroySurface(surface);
        return false;
    }

    const auto* source =
        static_cast<const unsigned char*>(surface->pixels);

    for (int y = 0; y < height; ++y)
    {
        std::memcpy(
            base.pixels.data() + static_cast<size_t>(y) * width,
            source + static_cast<size_t>(y) * surface->pitch,
            static_cast<size_t>(width) * sizeof(uint32_t));
    }

    if (SDL_MUSTLOCK(surface))
        SDL_UnlockSurface(surface);

    SDL_DestroySurface(surface);

    texture.mipmaps.clear();
    texture.mipmaps.push_back(std::move(base));
    texture.width = width;
    texture.height = height;
    texture.channels = 4;
    texture.path = path;

    texture.GenerateMipmaps();

    if (texture.mipmaps.empty())
    {
        SDL_Log("Failed to generate mipmaps: %s", path.c_str());
        return false;
    }

    SDL_Log(
        "Texture loaded: %s (%dx%d, %d mip levels)",
        path.c_str(),
        texture.width,
        texture.height,
        static_cast<int>(texture.mipmaps.size()));

    return true;
}

// Releases the pixel memory of every mip level and resets the size.
void TextureLoader::Unload(Texture& texture)
{
    std::vector<MipLevel>().swap(texture.mipmaps);
    texture.width = 0;
    texture.height = 0;
}
