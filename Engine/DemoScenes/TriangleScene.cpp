#include "TriangleScene.h"
#include "Core/Engine.h"

#include "Rendering/VertexColorShader.h"

// Puts the camera back in front of the triangles.
void TriangleScene::OnEnter(Engine& engine)
{
    engine.InitCameraPerspective();
}

// Does nothing, the triangles do not move.
void TriangleScene::Update(Engine& engine, float deltaTime)
{
}

// Draws the two vertex-colored triangles with the tile renderer.
void TriangleScene::Render(Engine& engine)
{
    const glm::mat4 modelViewProjection = engine.ViewProjection();
    const glm::mat3 normalMatrix(1.0f);
    const VertexColorShader shader;

    engine.BeginTileFrame();

    engine.DrawWorldTriangle(
        { { -1.0f, -1.0f, 0.0f }, { { 1, 0, 0 } } },
        { {  1.0f, -1.0f, 0.0f }, { { 0, 1, 0 } } },
        { {  0.0f,  1.0f, 0.0f }, { { 0, 0, 1 } } },
        modelViewProjection, normalMatrix, shader);

    engine.DrawWorldTriangle(
        { { -1.0f, -1.0f, -3.0f }, { { 1, 0, 0 } } },
        { {  1.0f, -1.0f, -3.0f }, { { 0, 1, 0 } } },
        { {  0.0f,  1.0f, -3.0f }, { { 0, 0, 1 } } },
        modelViewProjection, normalMatrix, shader);

    engine.EndTileFrame();
}
