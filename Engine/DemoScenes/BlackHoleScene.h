#pragma once

#include "Scene/Scene.h"
#include "Rendering/Particle.h"

#include <vector>
#include <cstdint>

class Engine;
class Framebuffer;

class BlackHoleScene : public Scene
{
public:
    void OnEnter(Engine& engine) override;
    void Update(Engine& engine, float deltaTime) override;
    void Render(Engine& engine) override;

private:
    struct OrbitData
    {
        float angle = 0.0f;
        float radius = 0.0f;
        float angularSpeed = 0.0f;
    };

    struct ProjectedParticle
    {
        float x = 0.0f;
        float y = 0.0f;
        float depth = 0.0f;
        float size = 1.0f;
        uint32_t color = 0;
    };

    void InitializeParticles();

    void RenderBlackHole(Framebuffer& framebuffer);
    void RenderAccretionDisk(Framebuffer& framebuffer);

    void SpawnParticle();
    bool ProjectParticle(const Particle& particle, const OrbitData& orbit, int width, int height, ProjectedParticle& result) const;

private:
    std::vector<Particle> m_particles;
    std::vector<OrbitData> m_orbitData;

    std::vector<ProjectedParticle> m_projectedParticles;

    std::vector<float> m_depthBuffer;

    float m_time = 0.0f;

    float m_centerX = 320.0f;
    float m_centerY = 180.0f;

    float m_innerRadius = 42.0f;
    float m_outerRadius = 135.0f;

    float m_cameraDistance = 300.0f;
    float m_cameraTilt = 0.75f;
    float m_focalLength = 450.0f;
};