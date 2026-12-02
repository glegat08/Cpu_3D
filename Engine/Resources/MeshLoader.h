#pragma once

#include <vector>
#include <string>

#include <glm/glm.hpp>

struct MeshVertex
{
    glm::vec3 position;
    glm::vec2 uv;
    glm::vec3 normal;
};

struct MeshTriangle
{
    MeshVertex v0;
    MeshVertex v1;
    MeshVertex v2;
};

class MeshLoader
{
public:
    // Loads every triangle of an OBJ file, filling missing UVs and normals with defaults.
    static bool LoadObj(const std::string& filepath, std::vector<MeshTriangle>& triangles);
};