#pragma once
#include <glm/glm.hpp>

class Camera
{
public:
    Camera() = default;
    virtual ~Camera() = default;

	enum class ProjectionType
	{
		Perspective,
		Orthographic
	};

	//Setters for camera properties
	// Chooses between perspective and orthographic projection.
	void SetProjectionType(ProjectionType type);

	// Sets the perspective projection parameters.
	void SetPerspective(float fov, float aspectRatio, float nearPlane, float farPlane);

	// Sets the orthographic projection parameters.
	void SetOrthographic(float left, float right, float bottom, float top, float nearPlane, float farPlane);

	//Setters for camera transform
	// Sets the camera position in world space.
	void SetPosition(const glm::vec3& pos);

	// Sets the direction the camera looks at.
	void SetDirection(const glm::vec3& forward);

	// Sets the camera up vector.
	void SetUp(const glm::vec3& up);

	//Getters for camera properties
	// Returns the matrix from world space to camera space.
	glm::mat4 GetViewMatrix() const;

	// Returns the projection matrix for the current projection type.
	glm::mat4 GetProjectionMatrix() const;
private:
	ProjectionType m_ProjectionType = ProjectionType::Perspective;

	//Transform properties
	glm::vec3 m_position = glm::vec3(0.0f);
	glm::vec3 m_forward = glm::vec3(0.0f, 0.0f, -1.0f);
	glm::vec3 m_up = glm::vec3(0.0f, 1.0f, 0.0f);

	//Perspective params
	float m_fovY = 60.0f;
	float m_aspect = 1.0f;
	float m_nearPlane = 0.1f;
	float m_farPlane = 100.0f;

	//Ortho params
	float m_left = -1.0f;
	float m_right = 1.0f;
	float m_bottom = -1.0f;
	float m_top = 1.0f;
};