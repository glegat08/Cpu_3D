#pragma once

#include "Scene/Scene.h"

class TriangleScene : public Scene
{
public:
    // Puts the camera back in front of the triangles.
    void OnEnter(Engine& engine) override;

    // Does nothing, the triangles do not move.
    void Update(Engine& engine, float deltaTime) override;

    // Draws the two vertex-colored triangles with the tile renderer.
    void Render(Engine& engine) override;
};
