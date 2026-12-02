#include "TriangleProjector.h"

#include <cmath>

namespace
{
    constexpr int OUT_LEFT = 1;
    constexpr int OUT_RIGHT = 2;
    constexpr int OUT_BOTTOM = 4;
    constexpr int OUT_TOP = 8;
    constexpr int OUT_NEAR = 16;
    constexpr int OUT_FAR = 32;

    constexpr int CLIP_PLANE_COUNT = 6;
    constexpr int MAX_POLYGON_VERTICES = 3 + CLIP_PLANE_COUNT;

    const glm::vec4 CLIP_PLANES[CLIP_PLANE_COUNT] = {
        { 1, 0, 0, 1 }, { -1, 0, 0, 1 },
        { 0, 1, 0, 1 }, { 0, -1, 0, 1 },
        { 0, 0, 1, 1 }, { 0, 0, -1, 1 }
    };

    struct ClipVertex
    {
        glm::vec4 position;
        Varyings varyings;
    };

    struct ClipPolygon
    {
        std::array<ClipVertex, MAX_POLYGON_VERTICES> vertices;
        int count = 0;
    };

    // Rejects invalid coordinates before clipping or perspective division.
    bool IsFinite(const glm::vec4& position)
    {
        return std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z) && std::isfinite(position.w);
    }

    // Returns one bit per clip plane that the point lies outside of.
    int OutCode(const glm::vec4& p)
    {
        int code = 0;
        if (p.x < -p.w) code |= OUT_LEFT;
        if (p.x > p.w) code |= OUT_RIGHT;
        if (p.y < -p.w) code |= OUT_BOTTOM;
        if (p.y > p.w) code |= OUT_TOP;
        if (p.z < -p.w) code |= OUT_NEAR;
        if (p.z > p.w) code |= OUT_FAR;
        return code;
    }

    // Returns the signed orientation of a clip-space triangle, positive when it faces the camera.
    float Orientation(const glm::vec4& a, const glm::vec4& b, const glm::vec4& c)
    {
        return glm::determinant(glm::mat3(glm::vec3(a.x, a.y, a.w), glm::vec3(b.x, b.y, b.w), glm::vec3(c.x, c.y, c.w)));
    }

    // Appends a vertex unless the polygon is already full.
    void Append(ClipPolygon& polygon, const ClipVertex& vertex)
    {
        if (polygon.count < MAX_POLYGON_VERTICES)
            polygon.vertices[polygon.count++] = vertex;
    }

    // Clips a polygon against one homogeneous plane into output.
    void Clip(const ClipPolygon& input, const glm::vec4& plane, ClipPolygon& output)
    {
        output.count = 0;

        if (input.count == 0)
            return;

        ClipVertex previous = input.vertices[input.count - 1];
        float previousDistance = glm::dot(plane, previous.position);

        for (int i = 0; i < input.count; ++i)
        {
            const ClipVertex& current = input.vertices[i];
            const float distance = glm::dot(plane, current.position);

            if ((previousDistance >= 0.0f) != (distance >= 0.0f))
            {
                const float t = previousDistance / (previousDistance - distance);
                Append(output, { previous.position * (1.0f - t) + current.position * t,
                    previous.varyings * (1.0f - t) + current.varyings * t });
            }

            if (distance >= 0.0f)
                Append(output, current);

            previous = current;
            previousDistance = distance;
        }
    }

    // Divides a clip-space vertex by w and maps it to framebuffer pixels, false if it cannot be projected.
    bool ToScreen(const glm::vec4& position, const Varyings& varyings, int width, int height, ScreenVertex& screen)
    {
        if (!IsFinite(position) || position.w <= 0.0f)
            return false;

        const float invW = 1.0f / position.w;
        const glm::vec3 ndc = glm::vec3(position) * invW;

        screen.position = { (ndc.x + 1.0f) * 0.5f * width, (1.0f - ndc.y) * 0.5f * height };
        screen.invW = invW;
        screen.varyings = varyings;
        screen.depth = glm::clamp(ndc.z * 0.5f + 0.5f, 0.0f, 1.0f);
        return true;
    }
}

// Chooses which triangle faces are discarded before clipping.
void TriangleProjector::SetCullMode(CullMode mode)
{
    m_cullMode = mode;
}

// Projects a triangle with its model-view-projection, culls and clips it, writes the screen triangles to output and returns how many.
int TriangleProjector::Project(
    const ModelVertex& v0, const ModelVertex& v1, const ModelVertex& v2,
    const glm::mat4& modelViewProjection, int width, int height, Triangles& output) const
{
    if (width <= 0 || height <= 0)
        return 0;

    const ModelVertex* vertices[3] = { &v0, &v1, &v2 };
    glm::vec4 positions[3];
    for (int i = 0; i < 3; ++i)
    {
        positions[i] = modelViewProjection * glm::vec4(vertices[i]->position, 1.0f);
        if (!IsFinite(positions[i]))
            return 0;
    }

    const int outCodes[3] = { OutCode(positions[0]), OutCode(positions[1]), OutCode(positions[2]) };
    if ((outCodes[0] & outCodes[1] & outCodes[2]) != 0)
        return 0;

    const float orientation = Orientation(positions[0], positions[1], positions[2]);
    if (orientation == 0.0f
        || (m_cullMode == CullMode::Back && orientation < 0.0f)
        || (m_cullMode == CullMode::Front && orientation > 0.0f))
        return 0;

    if ((outCodes[0] | outCodes[1] | outCodes[2]) == 0)
    {
        for (int i = 0; i < 3; ++i)
        {
            if (!ToScreen(positions[i], vertices[i]->varyings, width, height, output[0][i]))
                return 0;
        }

        return 1;
    }

    ClipPolygon polygons[2];
    int current = 0;
    for (int i = 0; i < 3; ++i)
        Append(polygons[current], { positions[i], vertices[i]->varyings });

    for (const glm::vec4& plane : CLIP_PLANES)
    {
        Clip(polygons[current], plane, polygons[1 - current]);
        current = 1 - current;
    }

    const ClipPolygon& polygon = polygons[current];
    std::array<ScreenVertex, MAX_POLYGON_VERTICES> screenVertices;
    for (int i = 0; i < polygon.count; ++i)
    {
        if (!ToScreen(polygon.vertices[i].position, polygon.vertices[i].varyings, width, height, screenVertices[i]))
            return 0;
    }

    int count = 0;
    for (int i = 1; i + 1 < polygon.count; ++i)
        output[count++] = { screenVertices[0], screenVertices[i], screenVertices[i + 1] };

    return count;
}