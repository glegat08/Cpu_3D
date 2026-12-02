#pragma once

#include "Camera.h"

class CameraController
{
public:
    // Moves along the camera axes: right, up and forward, in units per second.
    void Move(Camera& camera, const glm::vec3& input, float deltaTime, bool fast) const;

    // Applies mouse displacement without multiplying it by frame time.
    void Rotate(Camera& camera, const glm::vec2& mouseDelta) const;
};
