#pragma once

#include "PixelShader.h"
#include "Resources/Texture.h"

class TextureShader : public PixelShader
{
public:

    explicit TextureShader(const Texture& texture)
        : m_texture(texture)
    {
    }

    uint32_t Shade(const Fragment& fragment) const override;
    void ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const override;

private:

    const Texture& m_texture;
};