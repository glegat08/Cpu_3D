#include "TextureShader.h"

#include <glm/glm.hpp>
#include <cmath>

#if defined(_M_X64) || defined(__SSE2__) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define TEXTURE_SHADER_SSE2
#endif

uint32_t TextureShader::Shade(const Fragment& fragment) const
{
    return m_texture.Sample(
        fragment.varyings.uv.x,
        fragment.varyings.uv.y,
        0.0f);
}

void TextureShader::ShadeSpan(const VaryingSpan& span, uint32_t* pixels) const
{
    if (span.count <= 0 || m_texture.mipmaps.empty())
        return;

    const float mid = (span.count - 1) * 0.5f;

    const Varyings middle = span.start + span.step * mid;
    const float q = span.invWStart + span.invWStep * mid;

    glm::vec2 uvDx = span.uvDx;
    glm::vec2 uvDy = span.uvDy;

    if (span.perspective)
    {
        if (q <= 1e-8f)
            return;

        const float invQ = 1.0f / q;
        const float invQ2 = invQ * invQ;

        uvDx = (span.uvDx * q - middle.uv * span.invWDx) * invQ2;
        uvDy = (span.uvDy * q - middle.uv * span.invWDy) * invQ2;
    }

    int i = 0;
#ifdef TEXTURE_SHADER_SSE2
    const __m128 uStart = _mm_set1_ps(span.start.uv.x);
    const __m128 vStart = _mm_set1_ps(span.start.uv.y);

    const __m128 uStep = _mm_set1_ps(span.step.uv.x);
    const __m128 vStep = _mm_set1_ps(span.step.uv.y);

    const __m128 invWStart = _mm_set1_ps(span.invWStart);
    const __m128 invWStep = _mm_set1_ps(span.invWStep);

    const __m128 one = _mm_set1_ps(1.0f);
    __m128 offsets = _mm_setr_ps(0.0f, 1.0f, 2.0f, 3.0f);

    for (; span.count - i >= 4; i += 4)
    {
        __m128 u = _mm_add_ps(uStart, _mm_mul_ps(uStep, offsets));
        __m128 v = _mm_add_ps(vStart, _mm_mul_ps(vStep, offsets));

        if (span.perspective)
        {
            const __m128 invW = _mm_add_ps(invWStart, _mm_mul_ps(invWStep, offsets));
            const __m128 valid = _mm_cmpgt_ps(invW, _mm_set1_ps(1e-8f));
            const __m128 denominator = _mm_or_ps(_mm_and_ps(valid, invW), _mm_andnot_ps(valid, one));
            const __m128 w = _mm_div_ps(one, denominator);

            u = _mm_and_ps(valid, _mm_mul_ps(u, w));
            v = _mm_and_ps(valid, _mm_mul_ps(v, w));
        }

        float us[4];
        float vs[4];
        _mm_storeu_ps(us, u);
        _mm_storeu_ps(vs, v);

        for (int lane = 0; lane < 4; ++lane)
        {
            pixels[i + lane] = m_texture.SampleAnisotropic(us[lane], vs[lane], uvDx, uvDy, 8);
        }

        offsets = _mm_add_ps(offsets, _mm_set1_ps(4.0f));
    }
#endif

    for (; i < span.count; ++i)
    {
        glm::vec2 uv = span.start.uv + span.step.uv * static_cast<float>(i);

        if (span.perspective)
        {
            const float invW = span.invWStart + span.invWStep * static_cast<float>(i);
            if (invW > 1e-8f)
            {
                uv *= 1.0f / invW;
            }

            else
            {
                uv = glm::vec2(0.0f);
            }
        }

        pixels[i] = m_texture.SampleAnisotropic(uv.x, uv.y, uvDx, uvDy, 8);
    }
}
