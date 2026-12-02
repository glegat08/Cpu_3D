#include "ParticleScene.h"

#include "Core/Engine.h"
#include "Rendering/Framebuffer.h"
#include "SDL3/SDL.h"

namespace
{
    constexpr double BURST_INTERVAL = 1.0 / 6.0;
    const uint32_t PARTICULE_BACKGROUND =
        Framebuffer::PackColor(20, 20, 40);
}

void ParticleScene::OnEnter(Engine& engine)
{
    m_time = 0.0f;
    m_particleSystem = ParticleSystem();
    m_random.seed(123);
    TriggerExplosion(engine);
}

void ParticleScene::TriggerExplosion(Engine& engine)
{
    const float width = static_cast<float>(engine.m_framebuffer.GetWidth());
    const float height = static_cast<float>(engine.m_framebuffer.GetHeight());
    std::uniform_real_distribution<float> horizontal(0.20f, 0.80f);
    std::uniform_real_distribution<float> vertical(0.25f, 0.50f);
    m_particleSystem.Explode(width * horizontal(m_random), height * vertical(m_random), height / 360.0f);
}

void ParticleScene::Update(Engine& engine, float deltaTime)
{
    double remaining = std::max(0.0, static_cast<double>(deltaTime));
    while (m_time + remaining >= BURST_INTERVAL)
    {
        const double step = BURST_INTERVAL - m_time;
        m_particleSystem.Update(static_cast<float>(step));
        remaining -= step;
        m_time = 0.0;
        TriggerExplosion(engine);
    }

    m_particleSystem.Update(static_cast<float>(remaining));
    m_time += remaining;
}

void ParticleScene::Render(Engine& engine)
{
	//Remove the background color to see only the particles.
	engine.m_framebuffer.ClearColor(PARTICULE_BACKGROUND);

    m_particleSystem.Render(engine.m_framebuffer);
}

void ParticleScene::OnKeyDown(Engine& engine, SDL_Keycode key)
{
    if (key == SDLK_R)
    {
        TriggerExplosion(engine);
    }
}