#include "FlowScene.h"
#include "Core/Engine.h"

// Creates the effect on the shared render threads.
FlowScene::FlowScene(ThreadPool& pool)
    : m_renderer(pool)
{
}

// Advances the animation by the elapsed time, unless it is paused.
void FlowScene::Update(Engine& engine, float deltaTime)
{
    if (!m_paused)
        m_time += deltaTime;
}

// Draws the effect on all render threads and records its counters.
void FlowScene::Render(Engine& engine)
{
    m_renderer.Render(engine.m_framebuffer, m_time);
    engine.m_stats.Collect(m_renderer.GetThreadStats(), 0);
}
