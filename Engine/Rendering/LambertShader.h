#pragma once

#include <cstdint>

#include <glm/glm.hpp>

#include "PixelShader.h"
#include "Resources/Texture.h"
#include "Scene/Light.h"

class LambertShader : public PixelShader
{
public:
    // Stores the light as a normalized direction toward it, plus the ambient level.
    LambertShader(const Light& light, float ambient);

    // Stores the light and a texture that replaces the vertex color.
    LambertShader(const Light& light, float ambient, const Texture& texture);

    // Lights the base color with the interpolated normal.
    uint32_t Shade(const Fragment& fragment) const override;

    // Picks the span loop matching the perspective and texture settings.
    void ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const override;

private:
    glm::vec3 m_toLight;
    glm::vec3 m_lightColor;
    float m_ambient;
    const Texture* m_texture = nullptr;
};
