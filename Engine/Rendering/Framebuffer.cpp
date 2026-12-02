#include "Framebuffer.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace
{
    constexpr float FAR_DEPTH = 1.0f;
}

// Allocates the color and depth buffers at the given size.
Framebuffer::Framebuffer(int width, int height)
    : m_width(width)
    , m_height(height)
{
    assert(width > 0 && height > 0);

    const size_t count = static_cast<size_t>(width) * static_cast<size_t>(height);
    m_color.assign(count, PackColor(0, 0, 0));
    m_depth.assign(count, FAR_DEPTH);
}

// Returns the width in pixels.
int Framebuffer::GetWidth() const
{
    return m_width;
}

// Returns the height in pixels.
int Framebuffer::GetHeight() const
{
    return m_height;
}

// Returns the size of one row in bytes.
int Framebuffer::Pitch() const
{
    return m_width * static_cast<int>(sizeof(uint32_t));
}

// Tells whether the pixel is inside the image.
bool Framebuffer::Contains(int x, int y) const
{
    return x >= 0 && x < m_width && y >= 0 && y < m_height;
}

// Fills the whole image with a color.
void Framebuffer::ClearColor(uint32_t color)
{
    std::fill(m_color.begin(), m_color.end(), color);
}

// Fills the whole image with a predefined color.
void Framebuffer::ClearColor(Color color)
{
    ClearColor(static_cast<uint32_t>(color));
}

// Resets the whole depth buffer to the far plane.
void Framebuffer::ClearDepth()
{
    std::fill(m_depth.begin(), m_depth.end(), FAR_DEPTH);
}

// Fills a rectangle with a color and resets its depth to the far plane.
void Framebuffer::ClearRect(const PixelRect& rect, uint32_t color)
{
    const size_t count = static_cast<size_t>(rect.maxX - rect.minX + 1);

    for (int y = rect.minY; y <= rect.maxY; ++y)
    {
        std::fill_n(m_color.data() + Index(rect.minX, y), count, color);
        std::fill_n(m_depth.data() + Index(rect.minX, y), count, FAR_DEPTH);
    }
}

// Writes a pixel color if the pixel is inside the image.
void Framebuffer::SetPixel(int x, int y, uint32_t color)
{
    if (Contains(x, y))
        m_color[Index(x, y)] = color;
}

// Writes a predefined color to a pixel if it is inside the image.
void Framebuffer::SetPixel(int x, int y, Color color)
{
    SetPixel(x, y, static_cast<uint32_t>(color));
}

// Reads the color of a pixel.
uint32_t Framebuffer::GetPixel(int x, int y) const
{
    return m_color[Index(x, y)];
}

// Gives access to the whole image for display.
const uint32_t* Framebuffer::Pixels() const
{
    return m_color.data();
}

// Returns the start of an image row.
uint32_t* Framebuffer::GetRow(int y)
{
    return m_color.data() + Index(0, y);
}

// Returns the start of a depth buffer row.
float* Framebuffer::GetDepthRow(int y)
{
    return m_depth.data() + Index(0, y);
}

// Keeps the fragment if it is closer than the stored depth.
bool Framebuffer::TestAndSetDepth(int x, int y, float z)
{
    if (!Contains(x, y) || !std::isfinite(z) || z < 0.0f || z > 1.0f)
    {
        return false;
    }

    float& stored = m_depth[Index(x, y)];

    if (z >= stored)
    {
        return false;
    }

    stored = z;
    return true;
}

// Packs four channels into a 32-bit ARGB color.
uint32_t Framebuffer::PackColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    return (static_cast<uint32_t>(a) << 24) |
        (static_cast<uint32_t>(r) << 16) |
            (static_cast<uint32_t>(g) << 8) |
        static_cast<uint32_t>(b);
}

// Converts pixel coordinates to an index into the buffers.
size_t Framebuffer::Index(int x, int y) const
{
    return static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x);
}
