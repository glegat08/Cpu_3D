#pragma once

#include "Rendering/FlowRenderer.h"
#include "Rendering/ThreadPool.h"
#include "Scene/Scene.h"

class FlowScene : public Scene
{
public:
    // Creates the effect on the shared render threads.
    explicit FlowScene(ThreadPool& pool);

    // Advances the animation by the elapsed time, unless it is paused.
    void Update(Engine& engine, float deltaTime) override;

    // Draws the effect on all render threads and records its counters.
    void Render(Engine& engine) override;

private:
    FlowRenderer m_renderer;
    double m_time = 0.0;
    bool m_paused = false;
};
