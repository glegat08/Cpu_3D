#include "CubeScene.h"
#include "Core/Engine.h"

#include "Rendering/LambertShader.h"
#include "Rendering/AlphaShader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

namespace
{
    constexpr float ROTATION_SPEED = 0.5f;
}

// Puts the camera back in front of the cubes.
void CubeScene::OnEnter(Engine& engine)
{
    engine.InitCameraPerspective();

    engine.m_camera.SetDirection(glm::vec3(0.0f, 0.0f, -1.0f));
}

//Turns the cubes by the elapsed time.
void CubeScene::Update(Engine& engine, float deltaTime)
{
    //Main rotation
    m_rotation += ROTATION_SPEED * deltaTime;

    //Main mesh
    m_mainTransform.m_rotation.y = m_rotation;

    // Red cube
    m_redTransform.m_position = glm::vec3(-4.0f, std::sin(m_rotation * 2.0f), -4.0f);
    m_redTransform.m_rotation.x = m_rotation * 3.0f;

    // Blue cube
    m_blueTransform.m_position = glm::vec3(4.0f, 0.0f, -4.0f + std::sin(m_rotation) * 2.0f);
    m_blueTransform.m_rotation = glm::vec3(m_rotation * 2.0f, m_rotation * 2.0f, 0.0f);

    m_cameraTime += deltaTime;

    const float radius = 6.0f;
    const float cameraSpeed = 0.5f;

	//Camera moves in a circular path around the scene, with a slight vertical oscillation
    glm::vec3 cameraPosition(
        -1.0f + std::sin(m_cameraTime * cameraSpeed) * radius,
        1.0f + std::sin(m_cameraTime * 0.5f) * 1.5f,
        -2.0f + std::cos(m_cameraTime * cameraSpeed) * radius);

    //Camera looks at the center of the scene
    glm::vec3 target(0.0f, 0.0f, -3.0f);

    engine.m_camera.SetPosition(cameraPosition);
    engine.m_camera.SetDirection(glm::normalize(target - cameraPosition));
}

// Draws the mesh and two opaque cubes, with a third translucent cube in front.
void CubeScene::Render(Engine& engine)
{
    const glm::mat4 rotatingModel = m_mainTransform.GetModelMatrix();
    const glm::mat4 redModel = m_redTransform.GetModelMatrix();
    const glm::mat4 blueModel = m_blueTransform.GetModelMatrix();

    const glm::mat4 transparentModel = glm::rotate(
        glm::translate(glm::mat4(1.0f), glm::vec3(std::sin(m_rotation) * 1.2f, 0.0f, 1.5f)),
        m_rotation, glm::vec3(0.0f, 1.0f, 0.0f));

    const LambertShader litTexture1(engine.m_light, Engine::AMBIENT, engine.m_texture1);
	const LambertShader litTexture2(engine.m_light, Engine::AMBIENT, engine.m_texture2);
    const LambertShader litTexture3(engine.m_light, Engine::AMBIENT, engine.m_texture3);

    m_viewProjection = engine.ViewProjection();

    const LambertShader litTexture4(engine.m_light, Engine::AMBIENT, engine.m_texture4);
    const glm::mat4 viewProjection = engine.ViewProjection();
    const AlphaShader transparentCube(litTexture2, 0.40f);



    // A, B, C
    engine.DrawWorldTriangle(
        { { -2.0f, -1.0f, -5.0f },
        { { 1.0f, 1.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f } } },

        { {  2.0f, -1.0f, -5.0f },
        { { 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f }, { 0.0f, 0.0f, 1.0f } } },

        { {  2.0f,  1.0f, -5.0f },
        { { 1.0f, 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } } },
        m_viewProjection,
        glm::mat3(1.0f),
        litTexture2
    );

    // A, C, D
    engine.DrawWorldTriangle(
        { { -2.0f, -1.0f, -5.0f },
        { { 1.0f, 1.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f } } },

        { {  2.0f,  1.0f, -5.0f },
        { { 1.0f, 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } } },

        { { -2.0f,  1.0f, -5.0f },
        { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } } },
        m_viewProjection,
        glm::mat3(1.0f),
        litTexture2
    );

    engine.BeginTileFrame();
    engine.DrawMesh(engine.m_noeTriangles, engine.m_noeBounds, glm::vec3(1.0f), rotatingModel, viewProjection, litTexture4);
    engine.DrawMesh(engine.m_cubeTriangles, engine.m_cubeBounds, glm::vec3(1.0f, 0.0f, 0.0f), redModel, viewProjection, litTexture1);
    engine.DrawMesh(engine.m_cubeTriangles, engine.m_cubeBounds, glm::vec3(0.0f, 0.0f, 1.0f), blueModel, viewProjection, litTexture3);
    engine.m_projector.SetCullMode(TriangleProjector::CullMode::None);
    engine.DrawMesh(engine.m_cubeTriangles, engine.m_cubeBounds, glm::vec3(1.0f), transparentModel, viewProjection, transparentCube);
    engine.m_projector.SetCullMode(TriangleProjector::CullMode::Back);
    engine.EndTileFrame();
}