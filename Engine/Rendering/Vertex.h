#pragma once

#include <glm/glm.hpp>

struct Varyings
{
    glm::vec3 color = glm::vec3(1.0f);
    glm::vec2 uv = glm::vec2(0.0f);
    glm::vec3 normal = glm::vec3(0.0f, 0.0f, 1.0f);
};

struct ScreenVertex
{
    glm::vec2 position;
    float invW;
    Varyings varyings;
    float depth = 0.0f;
};

struct ModelVertex
{
    glm::vec3 position;
    Varyings varyings;
};

// Multiplies every attribute by a scalar.
inline Varyings operator*(const Varyings& v, float s)
{
    return { v.color * s, v.uv * s, v.normal * s };
}

// Adds two sets of attributes.
inline Varyings operator+(const Varyings& a, const Varyings& b)
{
    return { a.color + b.color, a.uv + b.uv, a.normal + b.normal };
}
