#include "FlatColorShader.h"

#include <algorithm>

// Creates a flat color shader from a predefined color.
FlatColorShader::FlatColorShader(Color color)
    : m_color(static_cast<uint32_t>(color))
{
}

// Creates a flat color shader from a 32-bit color.
FlatColorShader::FlatColorShader(uint32_t color)
    : m_color(color)
{
}

// Returns the flat color for any fragment.
uint32_t FlatColorShader::Shade(const Fragment&) const
{
    return m_color;
}

// Fills the whole span with the flat color at once.
void FlatColorShader::ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const
{
    std::fill_n(pixels, span.count, m_color);
}
