#pragma once
#include "Particle.h"
#include <vector>
#include <cstdint>
#include <random>

class Framebuffer;

class ParticleSystem
{
public:
    void Explode(float x, float y, float scale = 1.0f);
    void Update(float deltaTime);
    void Render(Framebuffer& framebuffer);

private:
    void SpawnParticle();
	void DrawParticle(Framebuffer& framebuffer, const Particle& particle);

private:
    std::vector<Particle> m_particles;
    std::mt19937 m_random{ 42 };
    bool m_exploding = false;
    float m_gravity = 0.0f;

    float m_spawnTimer = 0.0f;
    float m_spawnInterval = 0.02f;

    float m_emitterX = 320.0f;
    float m_emitterY = 180.0f;

    float m_orbitAngle = 0.0f;
    float m_orbitRadius = 60.0f;
    float m_orbitSpeed = 2.0f;

	bool m_initialized = false;
};