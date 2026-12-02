#include "ParticleSystem.h"
#include "Rendering/Framebuffer.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr float TWO_PI = 6.28318530718f;
    constexpr size_t PARTICLES_PER_BURST = 800;
    constexpr size_t MAX_PARTICLES = 9600;
    constexpr float AIR_DRAG = 0.85f;
}

void ParticleSystem::Explode(float x, float y, float scale)
{
    if (!m_exploding)
    {
        m_particles.clear();
    }

    if (m_particles.size() + PARTICLES_PER_BURST > MAX_PARTICLES)
    {
        const size_t removeCount = m_particles.size() + PARTICLES_PER_BURST - MAX_PARTICLES;
        m_particles.erase(m_particles.begin(), m_particles.begin() + removeCount);
    }

    m_particles.reserve(MAX_PARTICLES);
    m_exploding = true;
    scale = std::max(scale, 0.01f);
    m_gravity = 70.0f * scale;
    std::uniform_real_distribution<float> random(0.0f, 1.0f);

    const uint8_t palette[][3] = {
        { 255, 185, 65 }, { 255, 65, 45 }, { 85, 255, 120 },
        { 100, 160, 255 }, { 220, 100, 255 }
    };

    std::uniform_int_distribution<int> chooseColor(0, 4);
    const auto& color = palette[chooseColor(m_random)];
    for (size_t i = 0; i < PARTICLES_PER_BURST; ++i)
    {
        const float angle = random(m_random) * TWO_PI;
        const float depthDirection = random(m_random) * 2.0f - 1.0f;
        const float projectedRadius = std::sqrt(1.0f - depthDirection * depthDirection);
        const float speed = (110.0f + random(m_random) * 45.0f) * projectedRadius * scale;
        Particle particle{};
        particle.x = x;
        particle.y = y;

        particle.vx = std::cos(angle) * speed;
        particle.vy = std::sin(angle) * speed;

        particle.maxLife = 0.8f + random(m_random);
        particle.life = particle.maxLife;
        particle.size = (0.7f + random(m_random) * 0.8f) * scale;

        particle.R = color[0];
        particle.G = color[1];
        particle.B = color[2];
        m_particles.push_back(particle);
    }
}

void ParticleSystem::Update(float deltaTime)
{
    deltaTime = std::max(deltaTime, 0.0f);
    if (m_exploding)
    {
        const float damping = std::exp(-AIR_DRAG * deltaTime);
        const float travel = (1.0f - damping) / AIR_DRAG;
        const float terminalSpeed = m_gravity / AIR_DRAG;
        for (Particle& particle : m_particles)
        {
            particle.life -= deltaTime;
            particle.x += particle.vx * travel;
            particle.y += (particle.vy - terminalSpeed) * travel + terminalSpeed * deltaTime;
            particle.vx *= damping;
            particle.vy = (particle.vy - terminalSpeed) * damping + terminalSpeed;
        }

        m_particles.erase(std::remove_if(m_particles.begin(), m_particles.end(), [](const Particle& particle)
        {
            return particle.life <= 0.0f;
        }), m_particles.end());

        return;
    }

    if (!m_initialized)
    {
        SpawnParticle();
        m_initialized = true;
    }

    //rotating angle
    m_orbitAngle = std::fmod(m_orbitAngle + m_orbitSpeed * deltaTime, TWO_PI);

	float reverseOrbitAngle = -m_orbitAngle; // Reverse angle for the second particle

    if (m_particles.size() >= 3)
    {
        Particle& orbiter = m_particles[1];
		Particle& reverseOrbiter = m_particles[2];

        orbiter.x = m_particles[0].x + std::cos(m_orbitAngle) * m_orbitRadius;
        orbiter.y = m_particles[0].y + std::sin(m_orbitAngle) * m_orbitRadius;

		reverseOrbiter.x = m_particles[0].x - std::cos(reverseOrbitAngle) * m_orbitRadius;
		reverseOrbiter.y = m_particles[0].y - std::sin(reverseOrbitAngle) * m_orbitRadius;
    }
}

void ParticleSystem::Render(Framebuffer& framebuffer)
{
    for (const Particle& particle : m_particles)
    {
        DrawParticle(framebuffer, particle);
    }
}

void ParticleSystem::DrawParticle(Framebuffer& framebuffer, const Particle& particle)
{
    const float remaining = m_exploding ? std::clamp(particle.life / particle.maxLife, 0.0f, 1.0f) : 1.0f;
    const float brightness = remaining * remaining;
    const float hot = m_exploding ? std::max(0.0f, (remaining - 0.8f) * 5.0f) : 0.0f;
    const float age = particle.maxLife - particle.life;
    const int samples = m_exploding ? 4 : 1;
    const int radius = std::max(1, static_cast<int>(particle.size * (m_exploding ? 2.0f : 1.0f)));
    const int radiusSquared = radius * radius;

    for (int sample = samples - 1; sample >= 0; --sample)
    {
        const float trailTime = m_exploding ? std::min(age, sample * 0.018f) : 0.0f;
        const int centerX = static_cast<int>(particle.x - particle.vx * trailTime);
        const int centerY = static_cast<int>(particle.y - particle.vy * trailTime);
        const float strength = sample == 0 ? 1.0f : 0.25f / sample;

        for (int y = -radius; y <= radius; ++y)
        {
            const int pixelY = centerY + y;
            if (pixelY < 0 || pixelY >= framebuffer.GetHeight())
                continue;

            uint32_t* row = framebuffer.GetRow(pixelY);
            for (int x = -radius; x <= radius; ++x)
            {
                const int distanceSquared = x * x + y * y;
                if (distanceSquared > radiusSquared)
                    continue;

                const int pixelX = centerX + x;
                if (pixelX < 0 || pixelX >= framebuffer.GetWidth())
                    continue;

                if (!m_exploding)
                {
                    row[pixelX] = Framebuffer::PackColor(particle.R, particle.G, particle.B);
                    continue;
                }

                const float falloff = 1.0f - static_cast<float>(distanceSquared) / (radiusSquared + 1.0f);
                const float intensity = brightness * strength * falloff * falloff;
                const uint32_t background = row[pixelX];

                const auto glow = [&](uint8_t channel, int shift)
                {
                    const float color = channel + (255.0f - channel) * hot;

                    return static_cast<uint8_t>(std::min(255.0f, ((background >> shift) & 255) + color * intensity + 0.5f));
                };
                row[pixelX] = Framebuffer::PackColor(glow(particle.R, 16), glow(particle.G, 8), glow(particle.B, 0));
            }
        }
    }
}
void ParticleSystem::SpawnParticle()
{
    m_particles.clear();
    m_particles.reserve(2);

    //Red particle
    Particle redP{};

    redP.x = m_emitterX;
    redP.y = m_emitterY;
    redP.z = 0.0f;
    redP.size = 10.0f;

    redP.R = 255;
    redP.G = 50;
    redP.B = 50;

    m_particles.push_back(redP);

    //Blue particle
    Particle blueP{};

    blueP.x = m_emitterX + m_orbitRadius;
    blueP.y = m_emitterY;
    blueP.z = 0.0f;
    blueP.size = 8.0f;

    blueP.R = 50;
    blueP.G = 100;
    blueP.B = 255;

    m_particles.push_back(blueP);

	//Green particule
	Particle greenP{};
	greenP.x = m_emitterX - m_orbitRadius;
	greenP.y = m_emitterY;
	greenP.z = 0.0f;
	greenP.size = 6.0f;
	greenP.R = 50;
	greenP.G = 255;
	greenP.B = 50;

	m_particles.push_back(greenP);
}
