#pragma once
#include <cstdint>
#include <vector>
#include <glm/glm.hpp>

struct Mesh
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec2> uvs;
    std::vector<uint32_t> indices;
};