#pragma once

#include "Scene/Scene.h"
#include "Rendering/ThreadStats.h"

#include <vector>

class Engine;

class MWormholeScene : public Scene
{
public:
    // Restarts the 30-second sequence and sizes the per-thread counters.
    void OnEnter(Engine& engine) override;

    // Advances the sequence by the elapsed time and loops it every 30 seconds.
    void Update(Engine& engine, float deltaTime) override;

    // Draws the vortex of the current sequence, each row on a render thread.
    void Render(Engine& engine) override;

    // Restarts the sequence from the beginning when R is pressed.
    void OnKeyDown(Engine& engine, SDL_Keycode key) override;

private:
    std::vector<ThreadStats> m_threadStats;
    float m_time = 0.0f;
};