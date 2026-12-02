#pragma once
#include "BoundingBox.h"
#include <glm/glm.hpp>

struct Frustum
{
    // Extracts the six normalized frustum planes from a view-projection matrix.
    static Frustum FromMatrix(const glm::mat4& vp);

    // Tells whether the box's bounding sphere is at least partly inside the frustum.
    bool IsBoxInside(const BoundingBox& box) const;

    //6 planes of the frustum in the form of Ax + By + Cz + D = 0
    glm::vec4 left;
    glm::vec4 right;
    glm::vec4 top;
    glm::vec4 bottom;
    glm::vec4 nearP;
    glm::vec4 farP;
};