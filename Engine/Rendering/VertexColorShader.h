#pragma once

#include <cstdint>

#include "PixelShader.h"

class VertexColorShader : public PixelShader
{
public:
    // Returns the interpolated color of the fragment.
    uint32_t Shade(const Fragment& fragment) const override;

    // Picks the perspective or affine loop to shade the span.
    void ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const override;
};
