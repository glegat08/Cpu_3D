#pragma once
#include <glm/glm.hpp>

struct Transform
{
	// Builds the model matrix from position, rotation and scale.
	glm::mat4 GetModelMatrix() const;

	glm::vec3 m_position = glm::vec3(0.0f);
	//Yaw = X, Pitch = Y, Roll = Z
	glm::vec3 m_rotation = glm::vec3(0.0f);
	glm::vec3 m_scale = glm::vec3(1.0f);
};