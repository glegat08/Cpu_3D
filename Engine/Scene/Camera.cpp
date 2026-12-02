#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>

// Chooses between perspective and orthographic projection.
void Camera::SetProjectionType(ProjectionType type)
{
	m_ProjectionType = type;
}

// Sets the perspective projection parameters.
void Camera::SetPerspective(float fov, float aspectRatio, float nearPlane, float farPlane)
{
	m_fovY = fov;
	m_aspect = aspectRatio;
	m_nearPlane = nearPlane;
	m_farPlane = farPlane;
}

// Sets the orthographic projection parameters.
void Camera::SetOrthographic(float left, float right, float bottom, float top, float nearPlane, float farPlane)
{
	m_left = left;
	m_right = right;
	m_bottom = bottom;
	m_top = top;
	m_nearPlane = nearPlane;
	m_farPlane = farPlane;
}

// Sets the camera position in world space.
void Camera::SetPosition(const glm::vec3& pos)
{
	m_position = pos;
}

// Sets the direction the camera looks at.
void Camera::SetDirection(const glm::vec3& forward)
{
	m_forward = glm::normalize(forward);
}

// Sets the camera up vector.
void Camera::SetUp(const glm::vec3& up)
{
	m_up = glm::normalize(up);
}

// Returns the matrix from world space to camera space.
glm::mat4 Camera::GetViewMatrix() const
{
	return glm::lookAt(m_position, m_position + m_forward, m_up);
}

// Returns the projection matrix for the current projection type.
glm::mat4 Camera::GetProjectionMatrix() const
{
	if (m_ProjectionType == ProjectionType::Perspective)
	{
		return glm::perspective(glm::radians(m_fovY), m_aspect, m_nearPlane, m_farPlane);
	}

	else
	{
		return glm::ortho(m_left, m_right, m_bottom, m_top, m_nearPlane, m_farPlane);
	}
}