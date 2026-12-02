#pragma once

#include <glm/glm.hpp>

struct Span
{
    int y;
    int minX;
    int maxX;
    glm::vec3 barycentricStart;
    glm::vec3 barycentricStep;
};
