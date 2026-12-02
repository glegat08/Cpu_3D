#pragma once
#include <glm/glm.hpp>

struct Light
{
    glm::vec3 direction = glm::vec3(-1.0f, -1.0f, -1.0f);
    glm::vec3 color = glm::vec3(1.0f, 1.0f, 1.0f);
};