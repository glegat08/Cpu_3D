#pragma once

#include <cstdint>
#include <functional>

#include <glm/glm.hpp>

#include "PixelRect.h"
#include "Span.h"

class Rasterizer
{
public:
    using SpanFunction = std::function<void(const Span&)>;

    struct Edge
    {
        int64_t stepX;
        int64_t stepY;
        int64_t value;
        int64_t bias;
    };

    struct TriangleSetup
    {
        PixelRect box;
        Edge edges[3];
        float inverseArea;
        bool flipped;
    };

    // Walks the bounding box row by row and emits each span covered by the triangle.
    static void Rasterize(const glm::vec2& v0, const glm::vec2& v1, const glm::vec2& v2,
        const PixelRect& bounds, const SpanFunction& onSpan);

private:
    // Prepares the triangle: fixed point, winding, bounding box and edges.
    static bool Setup(const glm::vec2& v0, const glm::vec2& v1, const glm::vec2& v2,
        const PixelRect& bounds, TriangleSetup& setup);

    // Builds a span with the barycentrics of its first pixel and their per-pixel step.
    static Span MakeSpan(const TriangleSetup& setup, int y, 
        int minX, int maxX, int64_t w0, int64_t w1, int64_t w2);
};
