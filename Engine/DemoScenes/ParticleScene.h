#pragma once
#include "Scene/Scene.h"
#include "Rendering/ParticleSystem.h"

class Engine;

class ParticleScene : public Scene
{
public:
    void OnEnter(Engine& engine) override;
    void Update(Engine& engine, float deltaTime) override;
    void Render(Engine& engine) override;
    void OnKeyDown(Engine& engine, SDL_Keycode key) override;

private:
    void TriggerExplosion(Engine& engine);
    ParticleSystem m_particleSystem;
    double m_time = 0.0;
    std::mt19937 m_random{ 123 };
};
