#pragma once
#include <glm/glm.hpp>

struct BoundingBox
{
    // Returns a box that contains nothing yet, ready to grow with Expand.
    static BoundingBox Empty();

    // Grows the box just enough to contain the point.
    void Expand(const glm::vec3& point);

    // Returns the center of the box.
    glm::vec3 GetCenter() const;

    // Returns the radius of the sphere enclosing the box.
    float GetRadius() const;
    glm::vec3 m_min;
    glm::vec3 m_max;
};