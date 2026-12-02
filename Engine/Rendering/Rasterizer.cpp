#include "Rasterizer.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr int SUBPIXEL_BITS = 8;
    constexpr int64_t SUBPIXEL_SCALE = int64_t(1) << SUBPIXEL_BITS;
    constexpr int64_t HALF_PIXEL = SUBPIXEL_SCALE / 2;
    constexpr float MAX_COORDINATE = 16384.0f;

    struct FixedVertex
    {
        int64_t x;
        int64_t y;
    };

    // Checks that the vertex stays within the range supported by fixed point.
    bool IsWithinRange(const glm::vec2& v)
    {
        return std::fabs(v.x) <= MAX_COORDINATE && std::fabs(v.y) <= MAX_COORDINATE;
    }

    // Converts a pixel position to subpixel fixed point.
    FixedVertex ToFixed(const glm::vec2& v)
    {
        const float scale = static_cast<float>(SUBPIXEL_SCALE);
        return { std::llround(v.x * scale), std::llround(v.y * scale) };
    }

    // Tells whether the edge is a top or left edge for the top-left rule.
    bool IsTopLeft(int64_t dx, int64_t dy)
    {
        return dy < 0 || (dy == 0 && dx > 0);
    }

    // Builds the edge function and its x and y steps from the box corner.
    Rasterizer::Edge MakeEdge(const FixedVertex& a, const FixedVertex& b, int64_t startX, int64_t startY)
    {
        const int64_t dx = b.x - a.x;
        const int64_t dy = b.y - a.y;

        Rasterizer::Edge edge;
        edge.stepX = -dy * SUBPIXEL_SCALE;
        edge.stepY = dx * SUBPIXEL_SCALE;
        edge.bias = IsTopLeft(dx, dy) ? 0 : 1;
        edge.value = dx * (startY - a.y) - dy * (startX - a.x) - edge.bias;
        return edge;
    }

    // Returns the first pixel whose center is at or after the coordinate.
    int FirstPixelAtOrAfter(int64_t fixedCoordinate)
    {
        return static_cast<int>((fixedCoordinate - HALF_PIXEL + SUBPIXEL_SCALE - 1) >> SUBPIXEL_BITS);
    }

    // Returns the last pixel whose center is at or before the coordinate.
    int LastPixelAtOrBefore(int64_t fixedCoordinate)
    {
        return static_cast<int>((fixedCoordinate - HALF_PIXEL) >> SUBPIXEL_BITS);
    }
}

// Walks the bounding box row by row and emits each span covered by the triangle.
void Rasterizer::Rasterize(const glm::vec2& v0, const glm::vec2& v1, const glm::vec2& v2,
    const PixelRect& bounds, const SpanFunction& onSpan)
{
    TriangleSetup setup;
    if (!Setup(v0, v1, v2, bounds, setup))
        return;

    Edge e0 = setup.edges[0];
    Edge e1 = setup.edges[1];
    Edge e2 = setup.edges[2];

    for (int y = setup.box.minY; y <= setup.box.maxY; ++y)
    {
        int64_t w0 = e0.value;
        int64_t w1 = e1.value;
        int64_t w2 = e2.value;
        int x = setup.box.minX;

        while (x <= setup.box.maxX && (w0 | w1 | w2) < 0)
        {
            w0 += e0.stepX;
            w1 += e1.stepX;
            w2 += e2.stepX;
            ++x;
        }

        if (x <= setup.box.maxX)
        {
            const int firstX = x;
            const int64_t firstW0 = w0;
            const int64_t firstW1 = w1;
            const int64_t firstW2 = w2;

            while (x <= setup.box.maxX && (w0 | w1 | w2) >= 0)
            {
                w0 += e0.stepX;
                w1 += e1.stepX;
                w2 += e2.stepX;
                ++x;
            }

            onSpan(MakeSpan(setup, y, firstX, x - 1, firstW0, firstW1, firstW2));
        }

        e0.value += e0.stepY;
        e1.value += e1.stepY;
        e2.value += e2.stepY;
    }
}

// Builds a span with the barycentrics of its first pixel and their per-pixel step.
Span Rasterizer::MakeSpan(const TriangleSetup& setup, int y, int minX, int maxX,
    int64_t w0, int64_t w1, int64_t w2)
{
    const float inverseArea = setup.inverseArea;

    const glm::vec3 start(static_cast<float>(w1 + setup.edges[1].bias) * inverseArea,
        static_cast<float>(w2 + setup.edges[2].bias) * inverseArea,
        static_cast<float>(w0 + setup.edges[0].bias) * inverseArea);

    const glm::vec3 step(static_cast<float>(setup.edges[1].stepX) * inverseArea,
        static_cast<float>(setup.edges[2].stepX) * inverseArea,
        static_cast<float>(setup.edges[0].stepX) * inverseArea);

    Span span;
    span.y = y;
    span.minX = minX;
    span.maxX = maxX;
    span.barycentricStart = setup.flipped ? glm::vec3(start.x, start.z, start.y) : start;
    span.barycentricStep = setup.flipped ? glm::vec3(step.x, step.z, step.y) : step;
    return span;
}

// Prepares the triangle: fixed point, winding, bounding box and edges.
bool Rasterizer::Setup(const glm::vec2& v0, const glm::vec2& v1, const glm::vec2& v2,
    const PixelRect& bounds, TriangleSetup& setup)
{
    if (!IsWithinRange(v0) || !IsWithinRange(v1) || !IsWithinRange(v2))
        return false;

    const FixedVertex a = ToFixed(v0);
    FixedVertex b = ToFixed(v1);
    FixedVertex c = ToFixed(v2);

    const int64_t area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (area == 0)
        return false;

    setup.flipped = area < 0;
    if (setup.flipped)
        std::swap(b, c);

    setup.inverseArea = 1.0f / static_cast<float>(setup.flipped ? -area : area);

    setup.box.minX = std::max(bounds.minX, FirstPixelAtOrAfter(std::min({ a.x, b.x, c.x })));
    setup.box.maxX = std::min(bounds.maxX, LastPixelAtOrBefore(std::max({ a.x, b.x, c.x })));
    setup.box.minY = std::max(bounds.minY, FirstPixelAtOrAfter(std::min({ a.y, b.y, c.y })));
    setup.box.maxY = std::min(bounds.maxY, LastPixelAtOrBefore(std::max({ a.y, b.y, c.y })));

    if (setup.box.minX > setup.box.maxX || setup.box.minY > setup.box.maxY)
        return false;

    const int64_t startX = static_cast<int64_t>(setup.box.minX) * SUBPIXEL_SCALE + HALF_PIXEL;
    const int64_t startY = static_cast<int64_t>(setup.box.minY) * SUBPIXEL_SCALE + HALF_PIXEL;

    setup.edges[0] = MakeEdge(a, b, startX, startY);
    setup.edges[1] = MakeEdge(b, c, startX, startY);
    setup.edges[2] = MakeEdge(c, a, startX, startY);
    return true;
}
