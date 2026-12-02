#pragma once

#include "PixelShader.h"
#include <algorithm>

class AlphaShader : public PixelShader
{
public:
    AlphaShader(const PixelShader& shader, float opacity)
        : m_shader(shader)
        , m_opacity(std::clamp(opacity, 0.0f, 1.0f))
    {
    }

    float GetOpacity() const override { return m_opacity; }

    uint32_t Shade(const Fragment& fragment) const override
    {
        return m_shader.Shade(fragment);
    }

    void ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const override
    {
        m_shader.ShadeSpan(span, pixels);
    }

private:
    const PixelShader& m_shader;
    float m_opacity;
};