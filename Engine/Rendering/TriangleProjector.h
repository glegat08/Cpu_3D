#pragma once

#include <array>

#include "Vertex.h"

class TriangleProjector
{
public:
    static constexpr int MAX_TRIANGLES = 7;

    using Triangle = std::array<ScreenVertex, 3>;
    using Triangles = std::array<Triangle, MAX_TRIANGLES>;

    enum class CullMode
    {
        None,
        Back,
        Front
    };

    // Chooses which triangle faces are discarded before clipping.
    void SetCullMode(CullMode mode);

    // Projects a triangle with its model-view-projection, culls and clips it, writes the screen triangles to output and returns how many.
    int Project(const ModelVertex& v0, const ModelVertex& v1, const ModelVertex& v2,
        const glm::mat4& modelViewProjection, int width, int height, Triangles& output) const;

private:
    CullMode m_cullMode = CullMode::None;
};
