#include "LambertShader.h"

namespace
{
    constexpr float CHANNEL_MAX = 255.0f;
    constexpr int MAX_ANISOTROPY = 4;

    struct LightParams
    {
        glm::vec3 toLight;
        glm::vec3 lightColor;
        float ambient;
    };

    // Converts a 32-bit ARGB pixel into a color between 0 and 1.
    glm::vec3 Unpack(uint32_t pixel)
    {
        return glm::vec3((pixel >> 16) & 0xFF, (pixel >> 8) & 0xFF, pixel & 0xFF) / CHANNEL_MAX;
    }

    // Applies the Lambert lighting to a base color and returns the packed pixel.
    uint32_t LightPixel(const glm::vec3& base, const glm::vec3& normal, const LightParams& light)
    {
        const float diffuse = glm::max(glm::dot(glm::normalize(normal), light.toLight), 0.0f);
        const glm::vec3 lit = base * (light.ambient + light.lightColor * diffuse);
        const glm::vec3 color = glm::clamp(lit, glm::vec3(0.0f), glm::vec3(1.0f)) * CHANNEL_MAX + 0.5f;

        return 0xFF000000u
            | (static_cast<uint32_t>(color.r) << 16)
            | (static_cast<uint32_t>(color.g) << 8)
            | static_cast<uint32_t>(color.b);
    }

    // Shades a span by stepping only the attributes Lambert needs, with or without perspective and texture.
    template <bool PERSPECTIVE, bool TEXTURED>
    void ShadeLitSpan(const VaryingSpan& span, uint32_t* pixels, const LightParams& light, const Texture* texture)
    {
        glm::vec3 color = span.start.color;
        glm::vec2 uv = span.start.uv;
        glm::vec3 normal = span.start.normal;
        float invW = span.invWStart;

        for (int i = 0; i < span.count; ++i)
        {
            const float w = PERSPECTIVE ? 1.0f / invW : 1.0f;

            if constexpr (TEXTURED)
            {
                const glm::vec2 texel = uv * w;
                const glm::vec2 uvDx = PERSPECTIVE ? (span.uvDx - texel * span.invWDx) * w : span.uvDx;
                const glm::vec2 uvDy = PERSPECTIVE ? (span.uvDy - texel * span.invWDy) * w : span.uvDy;
                pixels[i] = LightPixel(Unpack(texture->SampleAnisotropic(texel.x, texel.y, uvDx, uvDy, MAX_ANISOTROPY)),
                    normal, light);
                uv += span.step.uv;
            }
            else
            {
                pixels[i] = LightPixel(color * w, normal, light);
                color += span.step.color;
            }

            normal += span.step.normal;
            if constexpr (PERSPECTIVE)
                invW += span.invWStep;
        }
    }
}

// Stores the light as a normalized direction toward it, plus the ambient level.
LambertShader::LambertShader(const Light& light, float ambient)
    : m_toLight(glm::normalize(-light.direction))
    , m_lightColor(light.color)
    , m_ambient(ambient)
{
}

// Stores the light and a texture that replaces the vertex color.
LambertShader::LambertShader(const Light& light, float ambient, const Texture& texture)
    : LambertShader(light, ambient)
{
    m_texture = &texture;
}

// Lights the base color with the interpolated normal.
uint32_t LambertShader::Shade(const Fragment& fragment) const
{
    const glm::vec3 base = m_texture
        ? Unpack(m_texture->SampleAnisotropic(fragment.varyings.uv.x, fragment.varyings.uv.y,
            { fragment.dudx, fragment.dvdx }, { fragment.dudy, fragment.dvdy }, MAX_ANISOTROPY))
        : fragment.varyings.color;

    return LightPixel(base, fragment.varyings.normal, { m_toLight, m_lightColor, m_ambient });
}

// Picks the span loop matching the perspective and texture settings.
void LambertShader::ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const
{
    const LightParams light{ m_toLight, m_lightColor, m_ambient };

    if (m_texture)
    {
        if (span.perspective)
            ShadeLitSpan<true, true>(span, pixels, light, m_texture);
        else
            ShadeLitSpan<false, true>(span, pixels, light, m_texture);
    }
    else
    {
        if (span.perspective)
            ShadeLitSpan<true, false>(span, pixels, light, m_texture);
        else
            ShadeLitSpan<false, false>(span, pixels, light, m_texture);
    }
}
