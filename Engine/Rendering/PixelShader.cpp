#include "PixelShader.h"

// Default span shading that calls Shade for each pixel; must not modify the shader.
void PixelShader::ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const
{
    ForEachFragment(span, pixels, [this](const Fragment& fragment) { return Shade(fragment); });
}
