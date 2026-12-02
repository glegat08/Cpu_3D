#include "Frustum.h"

#include <initializer_list>

namespace
{
    // Scales a plane so its normal has unit length.
    glm::vec4 Normalize(const glm::vec4& plane)
    {
        return plane / glm::length(glm::vec3(plane));
    }
}

// Extracts the six normalized frustum planes from a view-projection matrix.
Frustum Frustum::FromMatrix(const glm::mat4& viewPoint)
{
	Frustum frustum;

    //Left
    frustum.left = glm::vec4
    (
        viewPoint[0][3] + viewPoint[0][0],
        viewPoint[1][3] + viewPoint[1][0],
        viewPoint[2][3] + viewPoint[2][0],
        viewPoint[3][3] + viewPoint[3][0]
    );

    //Right
    frustum.right = glm::vec4
    (
        viewPoint[0][3] - viewPoint[0][0],
        viewPoint[1][3] - viewPoint[1][0],
        viewPoint[2][3] - viewPoint[2][0],
        viewPoint[3][3] - viewPoint[3][0]
    );

    //Bottom
    frustum.bottom = glm::vec4
    (
        viewPoint[0][3] + viewPoint[0][1],
        viewPoint[1][3] + viewPoint[1][1],
        viewPoint[2][3] + viewPoint[2][1],
        viewPoint[3][3] + viewPoint[3][1]
    );

    //Top
    frustum.top = glm::vec4
    (
        viewPoint[0][3] - viewPoint[0][1],
        viewPoint[1][3] - viewPoint[1][1],
        viewPoint[2][3] - viewPoint[2][1],
        viewPoint[3][3] - viewPoint[3][1]
    );

    //Near
    frustum.nearP = glm::vec4
    (
        viewPoint[0][3] + viewPoint[0][2],
        viewPoint[1][3] + viewPoint[1][2],
        viewPoint[2][3] + viewPoint[2][2],
        viewPoint[3][3] + viewPoint[3][2]
    );

    //Far
    frustum.farP = glm::vec4
    (
        viewPoint[0][3] - viewPoint[0][2],
        viewPoint[1][3] - viewPoint[1][2],
        viewPoint[2][3] - viewPoint[2][2],
        viewPoint[3][3] - viewPoint[3][2]
    );

    for (glm::vec4* plane : { &frustum.left, &frustum.right, &frustum.bottom, &frustum.top, &frustum.nearP, &frustum.farP })
        *plane = Normalize(*plane);

    return frustum;
}

// Tells whether the box's bounding sphere is at least partly inside the frustum.
bool Frustum::IsBoxInside(const BoundingBox& box) const
{
    glm::vec3 center = box.GetCenter();
    float radius = box.GetRadius();

    auto isPlane = [&](const glm::vec4& plane)
        {
            float dist = glm::dot(glm::vec3(plane), center) + plane.w;
            return dist + radius >= 0.0f;
        };

    return isPlane(left)
        && isPlane(right)
        && isPlane(top)
        && isPlane(bottom)
        && isPlane(nearP)
        && isPlane(farP);
}