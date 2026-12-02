#define GLM_ENABLE_EXPERIMENTAL
#include "Transform.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

// Builds the model matrix from position, rotation and scale.
glm::mat4 Transform::GetModelMatrix() const
{
    glm::mat4 t = glm::translate(glm::mat4(1.0f), m_position);

	//Rotation with quaternions to avoid gimbal lock
    glm::quat q = glm::quat(m_rotation);
    glm::mat4 r = glm::toMat4(q);

    glm::mat4 s = glm::scale(glm::mat4(1.0f), m_scale);

    //return the model matrix
    return t * r * s;
}