#include "MeshLoader.h"

#include <tiny_obj_loader.h>
#include <SDL3/SDL_log.h>

#include <cmath>

namespace
{
    constexpr float MIN_NORMAL_LENGTH = 1e-12f;
    const glm::vec3 DEFAULT_NORMAL(0.0f, 0.0f, 1.0f);

    // Returns the position of the vertex the index points to.
    glm::vec3 ReadPosition(const tinyobj::attrib_t& attrib, const tinyobj::index_t& index)
    {
        return { attrib.vertices[3 * index.vertex_index + 0],
            attrib.vertices[3 * index.vertex_index + 1],
            attrib.vertices[3 * index.vertex_index + 2] };
    }

    // Returns the texture coordinate from the file, or (0, 0) when the vertex has none.
    glm::vec2 ReadUv(const tinyobj::attrib_t& attrib, const tinyobj::index_t& index)
    {
        if (index.texcoord_index < 0)
            return glm::vec2(0.0f);

        return { attrib.texcoords[2 * index.texcoord_index + 0],
            attrib.texcoords[2 * index.texcoord_index + 1] };
    }

    // Returns the unit normal of a triangle, or a default one when its corners are aligned and it has no area.
    glm::vec3 FaceNormal(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2)
    {
        const glm::vec3 normal = glm::cross(p1 - p0, p2 - p0);
        const float lengthSquared = glm::dot(normal, normal);
        return lengthSquared > MIN_NORMAL_LENGTH ? normal / std::sqrt(lengthSquared) : DEFAULT_NORMAL;
    }

    // Returns the vertex normal from the file, or the face normal when the file has none.
    glm::vec3 ReadNormal(const tinyobj::attrib_t& attrib, const tinyobj::index_t& index,
        const glm::vec3& faceNormal)
    {
        if (index.normal_index < 0)
            return faceNormal;

        return { attrib.normals[3 * index.normal_index + 0],
        attrib.normals[3 * index.normal_index + 1],
        attrib.normals[3 * index.normal_index + 2] };
    }
}

// Loads every triangle of an OBJ file, filling missing UVs and normals with defaults.
bool MeshLoader::LoadObj(const std::string& filepath, std::vector<MeshTriangle>& triangles)
{
    triangles.clear();

    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;

    std::string warn;
    std::string err;

    bool success = tinyobj::LoadObj(
        &attrib,
        &shapes,
        &materials,
        &warn,
        &err,
        filepath.c_str());

    if (!warn.empty())
        SDL_Log("TinyObj Warning: %s", warn.c_str());

    if (!err.empty())
        SDL_Log("TinyObj Error: %s", err.c_str());

    if (!success)
        return false;

    for (const auto& shape : shapes)
    {
        const auto& indices = shape.mesh.indices;

        for (size_t i = 0; i + 2 < indices.size(); i += 3)
        {
            MeshTriangle tri;

            const auto& i0 = indices[i + 0];
            const auto& i1 = indices[i + 1];
            const auto& i2 = indices[i + 2];

            tri.v0.position = ReadPosition(attrib, i0);
            tri.v1.position = ReadPosition(attrib, i1);
            tri.v2.position = ReadPosition(attrib, i2);

            tri.v0.uv = ReadUv(attrib, i0);
            tri.v1.uv = ReadUv(attrib, i1);
            tri.v2.uv = ReadUv(attrib, i2);

            const glm::vec3 faceNormal = FaceNormal(tri.v0.position, tri.v1.position, tri.v2.position);

            tri.v0.normal = ReadNormal(attrib, i0, faceNormal);
            tri.v1.normal = ReadNormal(attrib, i1, faceNormal);
            tri.v2.normal = ReadNormal(attrib, i2, faceNormal);

            triangles.push_back(tri);
        }
    }

    SDL_Log("OBJ loaded: %d triangles", static_cast<int>(triangles.size()));

    return true;
}