#include "CameraController.h"

#include <cmath>

namespace
{
    constexpr float MOVE_SPEED = 3.0f;
    constexpr float FAST_MULTIPLIER = 3.0f;
    constexpr float MOUSE_SENSITIVITY = 0.0025f;
}

// Moves along the camera axes: right, up and forward, in units per second.
void CameraController::Move(Camera& camera, const glm::vec3& input, float deltaTime, bool fast) const
{
    const float length = glm::length(input);
    if (length == 0.0f || !std::isfinite(deltaTime) || deltaTime <= 0.0f)
    {
        return;
    }

    const glm::mat4 world = glm::inverse(camera.GetViewMatrix());

    const glm::vec3 axes = input / glm::max(length, 1.0f);
    const glm::vec3 direction = glm::vec3(world[0]) * axes.x + glm::vec3(world[1]) * axes.y - glm::vec3(world[2]) * axes.z;

    const float speed = MOVE_SPEED * (fast ? FAST_MULTIPLIER : 1.0f);

    camera.SetPosition(glm::vec3(world[3]) + direction * speed * deltaTime);
}

// Applies mouse displacement without multiplying it by frame time.
void CameraController::Rotate(Camera& camera, const glm::vec2& mouseDelta) const
{
    const glm::vec3 forward = -glm::vec3(glm::inverse(camera.GetViewMatrix())[2]);

    const float yaw = std::atan2(forward.x, -forward.z) + mouseDelta.x * MOUSE_SENSITIVITY;
    const float limit = glm::radians(89.0f);
    const float pitch = glm::clamp(std::asin(glm::clamp(forward.y, -1.0f, 1.0f)) - mouseDelta.y * MOUSE_SENSITIVITY, -limit, limit);

    camera.SetDirection(glm::vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)));
    camera.SetUp(glm::vec3(0.0f, 1.0f, 0.0f));
}
