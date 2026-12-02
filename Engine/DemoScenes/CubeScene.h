#pragma once

#include "Math/Transform.h"
#include "Scene/Scene.h"

class CubeScene : public Scene
{
public:
    // Puts the camera back in front of the cubes.
    void OnEnter(Engine& engine) override;

    // Turns the cubes by the elapsed time.
    void Update(Engine& engine, float deltaTime) override;

    // Draws the three textured, lit cubes with the tile renderer.
    void Render(Engine& engine) override;

private:
	Transform m_mainTransform;
	Transform m_redTransform;
	Transform m_blueTransform;

    glm::mat4 m_viewProjection;
    float m_rotation = 0.0f;
    float m_cameraTime = 0.0f;
};
