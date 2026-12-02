#pragma once

#include "Framebuffer.h"
#include "PixelShader.h"
#include "Rasterizer.h"
#include "Vertex.h"

class Renderer
{
public:
    struct DrawStats
    {
        int coveredPixels = 0;
        int shadedPixels = 0;
    };

    struct PreparedTriangle
    {
        glm::vec2 positions[3];
        Varyings values[3];
        float invW[3];
        glm::vec3 depths;
        glm::vec2 uvDx;
        glm::vec2 uvDy;
        float invWDx;
        float invWDy;
        bool perspective;
    };

    // Binds the renderer to the image it draws into.
    explicit Renderer(Framebuffer& target);

    // Computes once what every span of a triangle needs: attributes ready to blend, depths and screen-space gradients.
    static PreparedTriangle Prepare(const ScreenVertex& v0, const ScreenVertex& v1, const ScreenVertex& v2);

    // Rasterizes a prepared triangle inside bounds, has the shader color each visible run of a span, and counts covered and shaded pixels.
    DrawStats Draw(const PreparedTriangle& triangle, const PixelShader& shader, const PixelRect& bounds) const;

private:
    Framebuffer& m_target;
};
