#include "Renderer.h"

#if defined(_M_X64) || defined(__SSE2__) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define RENDERER_SSE2
#endif

namespace
{
    // Blends the attributes of the three vertices with the given weights.
    Varyings Weighted(const Renderer::PreparedTriangle& triangle, const glm::vec3& weights)
    {
        return triangle.values[0] * weights.x + triangle.values[1] * weights.y + triangle.values[2] * weights.z;
    }

    // Blends the 1/w of the three vertices with the given weights.
    float WeightedInvW(const Renderer::PreparedTriangle& triangle, const glm::vec3& weights)
    {
        return triangle.invW[0] * weights.x + triangle.invW[1] * weights.y + triangle.invW[2] * weights.z;
    }

    // Returns the part of a span that starts at the given offset and covers the given number of pixels.
    VaryingSpan SubSpan(const VaryingSpan& span, int offset, int count)
    {
        VaryingSpan result = span;
        result.minX = span.minX + offset;
        result.count = count;
        result.start = span.start + span.step * static_cast<float>(offset);
        result.invWStart = span.invWStart + span.invWStep * static_cast<float>(offset);
        return result;
    }


    float GradientX(
        const glm::vec2& p0,
        const glm::vec2& p1,
        const glm::vec2& p2,
        float f0, float f1, float f2)
    {
        float det =
            (p1.x - p0.x) * (p2.y - p0.y) -
            (p2.x - p0.x) * (p1.y - p0.y);

        if (std::abs(det) < 1e-8f)
            return 0.0f;

        return (
            (f1 - f0) * (p2.y - p0.y) -
            (f2 - f0) * (p1.y - p0.y)
            ) / det;
    }

    float GradientY(
        const glm::vec2& p0,
        const glm::vec2& p1,
        const glm::vec2& p2,
        float f0, float f1, float f2)
    {
        float det =
            (p1.x - p0.x) * (p2.y - p0.y) -
            (p2.x - p0.x) * (p1.y - p0.y);

        if (std::abs(det) < 1e-8f)
            return 0.0f;

        return (
            (p1.x - p0.x) * (f2 - f0) -
            (p2.x - p0.x) * (f1 - f0)
            ) / det;
    }
}

// Binds the renderer to the image it draws into.
Renderer::Renderer(Framebuffer& target)
    : m_target(target)
{
}

// Computes once what every span of a triangle needs: attributes ready to blend, depths and screen-space gradients.
Renderer::PreparedTriangle Renderer::Prepare(const ScreenVertex& v0, const ScreenVertex& v1, const ScreenVertex& v2)
{
    PreparedTriangle triangle;
    triangle.positions[0] = v0.position;
    triangle.positions[1] = v1.position;
    triangle.positions[2] = v2.position;
    triangle.perspective = v0.invW != v1.invW || v0.invW != v2.invW;
    triangle.depths = glm::vec3(v0.depth, v1.depth, v2.depth);

    const ScreenVertex* vertices[3] = { &v0, &v1, &v2 };
    for (int i = 0; i < 3; ++i)
    {
        triangle.invW[i] = triangle.perspective ? vertices[i]->invW : 1.0f;
        triangle.values[i] = triangle.perspective ? vertices[i]->varyings * vertices[i]->invW : vertices[i]->varyings;
    }

    const glm::vec2& p0 = triangle.positions[0];
    const glm::vec2& p1 = triangle.positions[1];
    const glm::vec2& p2 = triangle.positions[2];
    const Varyings* values = triangle.values;

    triangle.uvDx = glm::vec2(GradientX(p0, p1, p2, values[0].uv.x, values[1].uv.x, values[2].uv.x),
        GradientX(p0, p1, p2, values[0].uv.y, values[1].uv.y, values[2].uv.y));
    triangle.uvDy = glm::vec2(GradientY(p0, p1, p2, values[0].uv.x, values[1].uv.x, values[2].uv.x),
        GradientY(p0, p1, p2, values[0].uv.y, values[1].uv.y, values[2].uv.y));
    triangle.invWDx = GradientX(p0, p1, p2, triangle.invW[0], triangle.invW[1], triangle.invW[2]);
    triangle.invWDy = GradientY(p0, p1, p2, triangle.invW[0], triangle.invW[1], triangle.invW[2]);
    return triangle;
}

// Rasterizes a prepared triangle inside bounds, has the shader color each visible run of a span, and counts covered and shaded pixels.
Renderer::DrawStats Renderer::Draw(const PreparedTriangle& triangle, const PixelShader& shader, const PixelRect& bounds) const
{
    DrawStats stats;
    const float opacity = glm::clamp(shader.GetOpacity(), 0.0f, 1.0f);

    if (opacity <= 0.0f)
    {
        return stats;
    }

    const bool transparent = opacity < 1.0f;
    std::vector<uint32_t> sourcePixels;

    const auto onSpan = [&](const Span& span)
    {
        VaryingSpan varyingSpan;
        varyingSpan.y = span.y;
        varyingSpan.minX = span.minX;
        varyingSpan.count = span.maxX - span.minX + 1;
        varyingSpan.perspective = triangle.perspective;
        varyingSpan.start = Weighted(triangle, span.barycentricStart);
        varyingSpan.step = Weighted(triangle, span.barycentricStep);
        varyingSpan.invWStart = WeightedInvW(triangle, span.barycentricStart);
        varyingSpan.invWStep = WeightedInvW(triangle, span.barycentricStep);
        varyingSpan.uvDx = triangle.uvDx;
        varyingSpan.uvDy = triangle.uvDy;
        varyingSpan.invWDx = triangle.invWDx;
        varyingSpan.invWDy = triangle.invWDy;
        stats.coveredPixels += varyingSpan.count;

        uint32_t* colorRow = m_target.GetRow(span.y);
        float* depthRow = m_target.GetDepthRow(span.y) + span.minX;
        const float depthStart = glm::dot(triangle.depths, span.barycentricStart);
        const float depthStep = glm::dot(triangle.depths, span.barycentricStep);
        int runStart = -1;

        // Keep visible runs continuous across SIMD groups and the scalar tail.
        const auto updateRun = [&](int i, bool visible)
        {
            if (visible && runStart < 0)
            {
                runStart = i;
            }
            else if (!visible && runStart >= 0)
            {
                const VaryingSpan run = SubSpan(varyingSpan, runStart, i - runStart);
                uint32_t* destination = colorRow + run.minX;
                if (transparent)
                {
                    sourcePixels.resize(run.count);
                    shader.ShadeSpan(run, sourcePixels.data());
                    for (int pixel = 0; pixel < run.count; ++pixel)
                    {
                        const uint32_t source = sourcePixels[pixel];
                        const uint32_t background = destination[pixel];
                        const auto blend = [&](int shift)
                        {
                            const float foreground = static_cast<float>((source >> shift) & 255);
                            const float behind = static_cast<float>((background >> shift) & 255);

                            return static_cast<uint8_t>(foreground * opacity + behind * (1.0f - opacity) + 0.5f);
                        };
                        destination[pixel] = Framebuffer::PackColor(blend(16), blend(8), blend(0));
                    }
                }

                else
                {
                    shader.ShadeSpan(run, destination);
                }

                stats.shadedPixels += run.count;
                runStart = -1;
            }
        };



        int i = 0;
#ifdef RENDERER_SSE2
        const __m128 zero = _mm_setzero_ps();

        const __m128 depthsStart = _mm_set1_ps(depthStart);
        const __m128 depthsStep = _mm_set1_ps(depthStep);

        const __m128 invWStart = _mm_set1_ps(varyingSpan.invWStart);
        const __m128 invWStep = _mm_set1_ps(varyingSpan.invWStep);

        __m128 offsets = _mm_setr_ps(0.0f, 1.0f, 2.0f, 3.0f);

        for (; varyingSpan.count - i >= 4; i += 4)
        {
            const __m128 depths = _mm_add_ps(depthsStart, _mm_mul_ps(depthsStep, offsets));
            const __m128 invWs = _mm_add_ps(invWStart, _mm_mul_ps(invWStep, offsets));
            const __m128 previous = _mm_loadu_ps(depthRow + i);
            const __m128 visible = _mm_and_ps(_mm_cmplt_ps(depths, previous), _mm_and_ps(_mm_cmpge_ps(depths, zero), _mm_cmpgt_ps(invWs, zero)));

            const int mask = _mm_movemask_ps(visible);

            if (mask != 0 && !transparent)
            {
                const __m128 updated = _mm_or_ps(_mm_and_ps(visible, depths), _mm_andnot_ps(visible, previous));
                _mm_storeu_ps(depthRow + i, updated);
            }

            if (mask == 15)
            {
                updateRun(i, true);
            }

            else if (mask == 0)
            {
                updateRun(i, false);
            }

            else
            {
                for (int lane = 0; lane < 4; ++lane)
                {
                    updateRun(i + lane, (mask & (1 << lane)) != 0);
                }
            }

            offsets = _mm_add_ps(offsets, _mm_set1_ps(4.0f));
        }
#endif

        for (; i < varyingSpan.count; ++i)
        {
            const float depth = depthStart + depthStep * static_cast<float>(i);
            const float invW = varyingSpan.invWStart + varyingSpan.invWStep * static_cast<float>(i);
            const bool visible = depth >= 0.0f && depth < depthRow[i] && invW > 0.0f;

            if (visible && !transparent)
            {
                depthRow[i] = depth;
            }

            updateRun(i, visible);
        }

        updateRun(varyingSpan.count, false);
    };

    Rasterizer::Rasterize(triangle.positions[0], triangle.positions[1], triangle.positions[2], bounds, std::cref(onSpan));
    return stats;
}
