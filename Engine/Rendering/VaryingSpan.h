#pragma once

#include "Vertex.h"
#include <glm/glm.hpp>

struct VaryingSpan
{
    int y = 0;
    int minX = 0;
    int count = 0;

    bool perspective = false;

    Varyings start;
    Varyings step;

    float invWStart = 1.0f;
    float invWStep = 0.0f;

    glm::vec2 uvDx{ 0.0f };
    glm::vec2 uvDy{ 0.0f };

    float invWDx = 0.0f;
    float invWDy = 0.0f;
};