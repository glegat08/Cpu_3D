#pragma once

#include <cstdint>

#include "Color.h"
#include "PixelShader.h"

class FlatColorShader : public PixelShader
{
public:
    // Creates a flat color shader from a predefined color.
    explicit FlatColorShader(Color color);

    // Creates a flat color shader from a 32-bit color.
    explicit FlatColorShader(uint32_t color);

    // Returns the flat color for any fragment.
    uint32_t Shade(const Fragment& fragment) const override;

    // Fills the whole span with the flat color at once.
    void ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const override;

private:
    uint32_t m_color;
};
