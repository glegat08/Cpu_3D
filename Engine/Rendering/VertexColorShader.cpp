#include "VertexColorShader.h"

#if defined(_M_X64) || defined(__SSE2__) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define VERTEX_COLOR_SSE2
#endif

namespace
{
    constexpr float CHANNEL_MAX = 255.0f;

    // Convert a color in a 0 to 255 range into a 32bit pixel
    uint32_t ToPixelScaled(const glm::vec3& scaled)
    {
        const glm::vec3 clamped = glm::clamp(scaled, glm::vec3(0.0f), glm::vec3(CHANNEL_MAX)) + 0.5f;

        return 0xFF000000u | (static_cast<uint32_t>(clamped.r) << 16) | (static_cast<uint32_t>(clamped.g) << 8) | static_cast<uint32_t>(clamped.b);
    }

#ifdef VERTEX_COLOR_SSE2

    // Clamps and rounds 4 channels before convert them to int
    __m128i ToChannels(__m128 values)
    {
        const __m128 clamped = _mm_min_ps(_mm_max_ps(values, _mm_setzero_ps()), _mm_set1_ps(CHANNEL_MAX));

        return _mm_cvttps_epi32(_mm_add_ps(clamped, _mm_set1_ps(0.5f)));
    }

    // Packs 4 independant color into 4 opaque ARGB pixel
    __m128i ToPixels(__m128 red, __m128 green, __m128 blue)
    {
        const __m128i r = _mm_slli_epi32(ToChannels(red), 16);
        const __m128i g = _mm_slli_epi32(ToChannels(green), 8);
        const __m128i b = ToChannels(blue);

        return _mm_or_si128(_mm_set1_epi32(-16777216), _mm_or_si128(r, _mm_or_si128(g, b)));
    }
#endif

    // Shades 4 pixels, then handles the remaining pixel individually
    template <bool PERSPECTIVE>
    void ShadeColors(const VaryingSpan& span, uint32_t* pixels)
    {
        const glm::vec3 colorStart = span.start.color * CHANNEL_MAX;
        const glm::vec3 colorStep = span.step.color * CHANNEL_MAX;
        int i = 0;

#ifdef VERTEX_COLOR_SSE2
        const __m128 redStart = _mm_set1_ps(colorStart.r);
        const __m128 greenStart = _mm_set1_ps(colorStart.g);
        const __m128 blueStart = _mm_set1_ps(colorStart.b);

        const __m128 redStep = _mm_set1_ps(colorStep.r);
        const __m128 greenStep = _mm_set1_ps(colorStep.g);
        const __m128 blueStep = _mm_set1_ps(colorStep.b);

        const __m128 invWStart = _mm_set1_ps(span.invWStart);
        const __m128 invWStep = _mm_set1_ps(span.invWStep);

        __m128 offsets = _mm_setr_ps(0.0f, 1.0f, 2.0f, 3.0f);

        for (; span.count - i >= 4; i += 4)
        {
            __m128 red = _mm_add_ps(redStart, _mm_mul_ps(redStep, offsets));
            __m128 green = _mm_add_ps(greenStart, _mm_mul_ps(greenStep, offsets));
            __m128 blue = _mm_add_ps(blueStart, _mm_mul_ps(blueStep, offsets));

            if constexpr (PERSPECTIVE)
            {
                const __m128 invW = _mm_add_ps(invWStart, _mm_mul_ps(invWStep, offsets));
                const __m128 w = _mm_div_ps(_mm_set1_ps(1.0f), invW);

                red = _mm_mul_ps(red, w);
                green = _mm_mul_ps(green, w);
                blue = _mm_mul_ps(blue, w);
            }

            _mm_storeu_si128(reinterpret_cast<__m128i*>(pixels + i), ToPixels(red, green, blue));
            offsets = _mm_add_ps(offsets, _mm_set1_ps(4.0f));
        }
#endif

        for (; i < span.count; ++i)
        {
            const glm::vec3 color = colorStart + colorStep * static_cast<float>(i);
            if constexpr (PERSPECTIVE)
            {
                const float invW = span.invWStart + span.invWStep * static_cast<float>(i);
                pixels[i] = ToPixelScaled(color * (1.0f / invW));
            }
            else
            {
                pixels[i] = ToPixelScaled(color);
            }
        }
    }
}

// Returns the interpolated color of the fragment.
uint32_t VertexColorShader::Shade(const Fragment& fragment) const
{
    return ToPixelScaled(fragment.varyings.color * CHANNEL_MAX);
}

// Picks the perspective or affine loop to shade the span.
void VertexColorShader::ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const
{
    if (span.perspective)
        ShadeColors<true>(span, pixels);
    else
        ShadeColors<false>(span, pixels);
}
