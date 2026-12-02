#include "BitmapFont.h"

#include <SDL3/SDL.h>

#include <cstdint>
#include <vector>

//Loads the bitmap font texture
bool BitmapFont::Load(const char* filepath)
{
    if (filepath == nullptr)
        return false;

    //Load the BMP image
    SDL_Surface* surface = SDL_LoadBMP(filepath);

    if (surface == nullptr)
    {
        SDL_Log("Failed to load font: %s", SDL_GetError());
        return false;
    }

    //Convert the image to ARGB8888
    SDL_Surface* convertedSurface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_ARGB8888);

    SDL_DestroySurface(surface);

    if (convertedSurface == nullptr)
        return false;

    //Check texture dimensions
    if (convertedSurface->w != 128 || convertedSurface->h != 128)
    {
        SDL_DestroySurface(convertedSurface);
        return false;
    }

    //Store texture information
    m_texture.path = filepath;
    m_texture.width = convertedSurface->w;
    m_texture.height = convertedSurface->h;
    m_texture.channels = 4;

    //Create the original mip level
    MipLevel level;

    level.width = convertedSurface->w;
    level.height = convertedSurface->h;

    level.pixels.resize(static_cast<size_t>(level.width) * level.height);

    //Copy pixels while removing the dark background
    for (int y = 0; y < level.height; ++y)
    {
        const uint32_t* sourceRow = reinterpret_cast<const uint32_t*>(
                static_cast<const uint8_t*>(convertedSurface->pixels)
                + y * convertedSurface->pitch);

        for (int x = 0; x < level.width; ++x)
        {
            uint32_t pixel = sourceRow[x];

            //Extract RGB channels
            const uint8_t r = (pixel >> 16) & 0xFF;
            const uint8_t g = (pixel >> 8) & 0xFF;
            const uint8_t b = pixel & 0xFF;

            //Calculate pixel brightness
            const uint8_t brightness = static_cast<uint8_t>((r + g + b) / 3);

            //Dark pixels become transparent
            if (brightness < 40)
                pixel = 0x00000000;
            else
                //Keep the original brightness as alpha
                pixel = (static_cast<uint32_t>(brightness) << 24) | 0x00FFFFFF;

            level.pixels[static_cast<size_t>(y) * level.width + x] = pixel;
        }
    }
    InitializeGlyphs();

    SDL_DestroySurface(convertedSurface);

    //Store the texture
    m_texture.mipmaps.clear();
    m_texture.mipmaps.push_back(std::move(level));

    return true;
}

void BitmapFont::InitializeGlyphs()
{
    m_glyphs['A'] = { 7, 9, 10, 12, 12 };
    m_glyphs['a'] = { 19, 12, 6, 9, 8 };

    m_glyphs['B'] = { 29, 9, 7, 12, 9 };
    m_glyphs['b'] = { 38, 9, 8, 12, 10 };

    m_glyphs['C'] = { 49, 9, 7, 12, 9 };
    m_glyphs['c'] = { 58, 12, 7, 9, 9 };

    m_glyphs['D'] = { 68, 9, 7, 12, 9 };
    m_glyphs['d'] = { 76, 9, 8, 12, 10 };

    m_glyphs['E'] = { 87, 9, 8, 12, 10 };
    m_glyphs['e'] = { 97, 12, 6, 9, 8 };

    m_glyphs['F'] = { 106, 9, 8, 12, 10 };
    m_glyphs['f'] = { 116, 9, 5, 12, 7 };

    m_glyphs['G'] = { 11, 27, 7, 12, 9 };
    m_glyphs['g'] = { 20, 29, 8, 13, 10 };

    m_glyphs['H'] = { 30, 27, 9, 12, 11 };
    m_glyphs['h'] = { 41, 27, 9, 12, 11 };

    m_glyphs['I'] = { 53, 27, 5, 12, 7 };
    m_glyphs['i'] = { 60, 27, 5, 12, 7 };

    m_glyphs['J'] = { 67, 27, 6, 15, 8 };
    m_glyphs['j'] = { 74, 27, 3, 15, 6 };

    m_glyphs['K'] = { 80, 27, 9, 12, 11 };
    m_glyphs['k'] = { 91, 27, 8, 12, 10 };

    m_glyphs['L'] = { 102, 27, 8, 12, 10 };
    m_glyphs['l'] = { 112, 27, 4, 12, 6 };

    m_glyphs['M'] = { 10, 47, 10, 12, 12 };
    m_glyphs['m'] = { 22, 50, 11, 9, 13 };

    m_glyphs['N'] = { 37, 47, 10, 12, 12 };
    m_glyphs['n'] = { 48, 50, 8, 9, 10 };

    m_glyphs['O'] = { 60, 47, 7, 12, 9 };
    m_glyphs['o'] = { 70, 50, 6, 9, 8 };

    m_glyphs['P'] = { 79, 47, 7, 12, 9 };
    m_glyphs['p'] = { 87, 50, 8, 12, 10 };

    m_glyphs['Q'] = { 98, 47, 8, 15, 10 };
    m_glyphs['q'] = { 108, 50, 7, 12, 9 };

    m_glyphs['R'] = { 14, 66, 8, 12, 10 };
    m_glyphs['r'] = { 25, 70, 6, 8, 8 };

    m_glyphs['S'] = { 34, 66, 6, 12, 8 };
    m_glyphs['s'] = { 42, 70, 6, 8, 8 };

    m_glyphs['T'] = { 50, 66, 8, 12, 10 };
    m_glyphs['t'] = { 60, 66, 5, 12, 7 };

    m_glyphs['U'] = { 68, 66, 10, 12, 12 };
    m_glyphs['u'] = { 82, 70, 7, 8, 9 };

    m_glyphs['V'] = { 91, 66, 10, 12, 12 };
    m_glyphs['v'] = { 102, 70, 8, 8, 10 };

    m_glyphs['W'] = { 18, 84, 13, 13, 15 };
    m_glyphs['w'] = { 31, 88, 10, 9, 12 };

    m_glyphs['X'] = { 44, 84, 7, 13, 9 };
    m_glyphs['x'] = { 53, 88, 8, 9, 10 };

    m_glyphs['Y'] = { 63, 84, 7, 13, 9 };
    m_glyphs['y'] = { 71, 88, 7, 12, 9 };

    m_glyphs['Z'] = { 82, 84, 6, 13, 8 };
    m_glyphs['z'] = { 90, 88, 6, 9, 8 };

    m_glyphs['1'] = { 15, 107, 5, 13, 7 };
    m_glyphs['2'] = { 23, 107, 6, 13, 8 };
    m_glyphs['3'] = { 33, 107, 6, 14, 8 };
    m_glyphs['4'] = { 42, 107, 8, 13, 10 };
    m_glyphs['5'] = { 53, 107, 6, 14, 8 };
    m_glyphs['6'] = { 63, 106, 6, 14, 8 };
    m_glyphs['7'] = { 71, 107, 6, 12, 8 };
    m_glyphs['8'] = { 80, 107, 6, 13, 8 };
    m_glyphs['9'] = { 90, 107, 6, 14, 8 };
    m_glyphs['0'] = { 100, 107, 6, 13, 8 };
}

void BitmapFont::DrawText(Framebuffer& framebuffer, const char* text, int x, int y, int scale, uint32_t color, float angle)
{
    if (text == nullptr || scale <= 0 || m_texture.mipmaps.empty())
        return;

    const MipLevel& font = m_texture.mipmaps[0];

    //Calculate text dimensions
    int textWidth = 0;
    int textHeight = 0;

    for (int i = 0; text[i] != '\0'; ++i)
    {
        unsigned char character = text[i];

        if (character == ' ')
        {
            textWidth += 6 * scale;
            continue;
        }

        if (character >= 128)
            continue;

        const Glyph& glyph = m_glyphs[character];

        textWidth += glyph.advance * scale;

        if (glyph.height * scale > textHeight)
            textHeight = glyph.height * scale;
    }

    //Calculate rotation
    const float radians = angle * 3.14159265f / 180.0f;

    const float cosAngle = cosf(radians);
    const float sinAngle = sinf(radians);

    //Calculate text center
    const float centerX = textWidth / 2.0f;
    const float centerY = textHeight / 2.0f;

    int cursorX = 0;

    //Draw each character
    for (int i = 0; text[i] != '\0'; ++i)
    {
        unsigned char character = text[i];

        if (character == ' ')
        {
            cursorX += 6 * scale;
            continue;
        }

        if (character >= 128)
            continue;

        const Glyph& glyph = m_glyphs[character];

        for (int gy = 0; gy < glyph.height; ++gy)
        {
            for (int gx = 0; gx < glyph.width; ++gx)
            {
                const int sourceX = glyph.x + gx;
                const int sourceY = glyph.y + gy;

                if (sourceX < 0 || sourceX >= font.width || sourceY < 0 || sourceY >= font.height)
                    continue;

                const uint32_t pixel = font.pixels[sourceY * font.width + sourceX];

                //Skip transparent pixels
                const uint8_t alpha = (pixel >> 24) & 0xFF;

                if (alpha == 0)
                    continue;

                //Scale each pixel
                for (int sy = 0; sy < scale; ++sy)
                {
                    for (int sx = 0; sx < scale; ++sx)
                    {
                        //Position relative to text center
                        const float localX = cursorX + gx * scale + sx - centerX;
                        const float localY = gy * scale + sy - centerY;

                        //Apply rotation
                        const float rotatedX = localX * cosAngle - localY * sinAngle;
                        const float rotatedY = localX * sinAngle + localY * cosAngle;

                        //Convert to framebuffer coordinates
                        const int destX = x + static_cast<int>(centerX + rotatedX);
                        const int destY = y + static_cast<int>(centerY + rotatedY);

                        if (framebuffer.Contains(destX, destY))
                            framebuffer.SetPixel(destX, destY, color);
                    }
                }
            }
        }

        cursorX += glyph.advance * scale;
    }
}