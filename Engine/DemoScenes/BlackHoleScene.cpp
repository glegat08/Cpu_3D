#include "DemoScenes/BlackHoleScene.h"

#include "Core/Engine.h"
#include "Rendering/Framebuffer.h"
#include "Rendering/Particle.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace
{
    constexpr float PI = 3.14159265359f;
    constexpr float TWO_PI = 2.0f * PI;

    constexpr int PARTICLE_COUNT = 5000;
    constexpr float PARTICLE_SPAWN_DURATION = 30.0f;

    constexpr float MIN_PARTICLE_SIZE = 3.0f;
    constexpr float MAX_PARTICLE_SIZE = 6.0f;

	//Convert RGB values to a 32-bit color value in ARGB format
    uint32_t MakeColor(uint8_t r, uint8_t g, uint8_t b)
    {
        return 0xFF000000u | (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);
    }

	//Assign a random float value between min and max
    float RandomFloat(float min, float max)
    {
        const float randomValue = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
        return min + randomValue * (max - min);
    }

	//Returns a color based on the radius of the particle, creating a gradient effect for the accretion disk (t = 0: yellow, t = 1: red)
    uint32_t GetDiskColor(float radius, float innerRadius, float outerRadius, float time)
    {
        const float t = std::clamp((radius - innerRadius) / (outerRadius - innerRadius), 0.0f, 1.0f);

		//Add a pulsating effect to the color based on time
        const float progress = std::clamp(time / 30.0f, 0.0f, 1.0f);

		//Starting color: yellow to orange
        const float startR = 255.0f;
        const float startG = 220.0f * (1.0f - t) + 35.0f * t;
        const float startB = 100.0f * (1.0f - t);

		//Ending color: blue to violet
        const float endR = 100.0f * (1.0f - t) + 180.0f * t;
        const float endG = 180.0f * (1.0f - t) + 40.0f * t;
        const float endB = 255.0f;

		//Interpolate between the starting and ending colors based on the progress of time
        const uint8_t r = static_cast<uint8_t>(startR + (endR - startR) * progress);
        const uint8_t g = static_cast<uint8_t>(startG + (endG - startG) * progress);
        const uint8_t b = static_cast<uint8_t>(startB + (endB - startB) * progress);

        return MakeColor(r, g, b);
    }
}

void BlackHoleScene::OnEnter(Engine& engine)
{
    m_time = 0.0f;

	//Get the image dimensions from the framebuffer to set up the scene parameters
    const int width = engine.m_framebuffer.GetWidth();
    const int height = engine.m_framebuffer.GetHeight();

	//Set the center of the scene to the middle of the framebuffer
    m_centerX = static_cast<float>(width) * 0.5f;
    m_centerY = static_cast<float>(height) * 0.5f;

	//Size of the disk and the black hole relative to the framebuffer size
    m_innerRadius = static_cast<float>(height) * 0.15f;
    m_outerRadius = static_cast<float>(height) * 0.40f;

	//Camera parameters to simulate a perspective view of the accretion disk
    m_cameraDistance = 300.0f;
    m_cameraTilt = 0.75f;
    m_focalLength = static_cast<float>(height) * 1.25f;

    InitializeParticles();

    m_depthBuffer.resize(static_cast<size_t>(width) * static_cast<size_t>(height), std::numeric_limits<float>::max());
}

//Init the particles with random positions, sizes, colors, and orbital parameters to simulate the accretion disk around the black hole
void BlackHoleScene::InitializeParticles()
{
	//Clear previous particle data
    m_particles.clear();
    m_orbitData.clear();
    m_projectedParticles.clear();

    //Reserve the space for the particles
    m_particles.reserve(PARTICLE_COUNT);
    m_orbitData.reserve(PARTICLE_COUNT);
    m_projectedParticles.reserve(PARTICLE_COUNT);
}

void BlackHoleScene::SpawnParticle()
{
    //Generate a random particle with random orbital parameters
    Particle particle{};
    OrbitData orbit{};

    //Randomly assign a radius between the inner and outer radius of the accretion disk
    orbit.radius = RandomFloat(m_innerRadius, m_outerRadius);
    orbit.angle = RandomFloat(0.0f, TWO_PI);
    //Fatser angular speed the closer the partcle is to theblack hole
    orbit.angularSpeed = 0.5f + 2.0f * (m_outerRadius / orbit.radius);

    //Calculate the initial position of the particle based on its orbital parameters
    particle.x = orbit.radius * std::cos(orbit.angle);
    //Randomly assign a vertical position
    particle.y = RandomFloat(-20.0f, 20.0f);
    particle.z = orbit.radius * std::sin(orbit.angle);

    particle.life = 1.0f;
    particle.maxLife = 1.0f;
    particle.size = RandomFloat(MIN_PARTICLE_SIZE, MAX_PARTICLE_SIZE);

    //Randomly assign a color to the particle, with a gradient from yellow to red
    particle.R = static_cast<uint8_t>(RandomFloat(200.0f, 255.0f));
    particle.G = static_cast<uint8_t>(RandomFloat(100.0f, 200.0f));
    particle.B = static_cast<uint8_t>(RandomFloat(50.0f, 150.0f));

    m_particles.push_back(particle);
    m_orbitData.push_back(orbit);
}

void BlackHoleScene::Update(Engine& engine, float deltaTime)
{
	m_time += deltaTime;
    m_time = std::min(m_time, PARTICLE_SPAWN_DURATION);

	//Spawn new particles over time until the maximum particle count is reached
    const float progress = m_time / PARTICLE_SPAWN_DURATION;

    const size_t targetParticleCount = static_cast<size_t>(progress * PARTICLE_COUNT);

	//Spawn new particles until the target particle count is reached
    while (m_particles.size() < targetParticleCount)
    {
        SpawnParticle();
    }

	//Update the position of each particle based on its orbital parameters and the elapsed time
	size_t particleCount = std::min(m_particles.size(), m_orbitData.size());

    for (size_t i = 0; i < particleCount; ++i)
    {
		Particle& particle = m_particles[i];
		OrbitData& orbit = m_orbitData[i];

		//Makes the particles orbit around the black hole by updating their angle
		orbit.angle += orbit.angularSpeed * deltaTime;

		//Keep the angle within the range [0, 2π] to avoid overflow
		if (orbit.angle > TWO_PI)
			orbit.angle -= TWO_PI;

		particle.x = orbit.radius * std::cos(orbit.angle);
		particle.y = RandomFloat(-0.5f, 0.5f);
		particle.z = orbit.radius * std::sin(orbit.angle);
    }
}

//Project a 3D particle to 2D screen space, taking into account the camera distance and tilt, and return whether the particle is visible on the screen
bool BlackHoleScene::ProjectParticle(const Particle& particle, const OrbitData& orbit, int width, int height, ProjectedParticle& result) const
{
	//Calculate the cos and sin of the camera tilt angle to apply a rotation transformation to the particle's position
    const float cosTilt = std::cos(m_cameraTilt);
    const float sinTilt = std::sin(m_cameraTilt);

	//Get the world coordinates of the particle after applying the camera tilt transformation
    const float worldX = particle.x;
    const float worldY = particle.y * cosTilt - particle.z * sinTilt;
    const float worldZ = particle.y * sinTilt + particle.z * cosTilt;

	//Distance between the camera and the particle along the view direction
    const float viewZ = m_cameraDistance - worldZ;

	//If the particle is behind the camera, it is not visible
    if (viewZ <= 1.0f)
    {
        return false;
    }

	//Project the 3D world coordinates to 2D screen coordinates
    result.x = static_cast<float>(width) * 0.5f + worldX * m_focalLength / viewZ;
    result.y = static_cast<float>(height) * 0.5f - worldY * m_focalLength / viewZ;
    result.depth = viewZ;

	//Close particles appear larger, while distant particles appear smaller, simulating fake perspective
    result.size = std::max(1.0f, particle.size * m_focalLength / viewZ);
    result.color = GetDiskColor(orbit.radius, m_innerRadius, m_outerRadius, m_time);

	//Check if the projected particle is within the screen bounds
    return result.x >= -m_outerRadius && result.x < static_cast<float>(width) + m_outerRadius && result.y >= -m_outerRadius && result.y < static_cast<float>(height) + m_outerRadius;
}

//Render the accretion disk by projecting all particles to 2D and drawing them on the framebuffer
void BlackHoleScene::RenderAccretionDisk(Framebuffer& framebuffer)
{
    const int width = framebuffer.GetWidth();
    const int height = framebuffer.GetHeight();

	//Get the total number of pixels in the framebuffer
    const size_t pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height);

	//Resize the depth buffer if necessary and initialize it to the maximum float value to represent the farthest depth
    if (m_depthBuffer.size() != pixelCount)
        m_depthBuffer.resize(pixelCount, std::numeric_limits<float>::max());

	//Reset the depth buffer to the maximum float value for each frame to ensure correct depth testing
    std::fill(m_depthBuffer.begin(), m_depthBuffer.end(), std::numeric_limits<float>::max());

    m_projectedParticles.clear();

	//Get the number of particles to process : minimize the number of particles to avoid out-of-bounds access
    const size_t particleCount = std::min(m_particles.size(), m_orbitData.size());

    //Project all particles 3D to 2D
    for (size_t i = 0; i < particleCount; ++i)
    {
        const Particle& particle = m_particles[i];
        const OrbitData& orbit = m_orbitData[i];

        ProjectedParticle projected{};

        //If the particle is visible on the screen, add it to the list of projected particles to be drawn
        if (ProjectParticle(particle, orbit, width, height, projected))
            m_projectedParticles.push_back(projected);
    }

    //Draw projected particles
    for (const ProjectedParticle& projected : m_projectedParticles)
    {
		//Get the center of the 2D projected particle in screen coordinates
        const int centerX = static_cast<int>(projected.x);
        const int centerY = static_cast<int>(projected.y);

		//Calculate the radius of the particle based on its size, ensuring it is at least 1 pixel in radius
        const int radius = std::max(1, static_cast<int>(projected.size * 0.5f));

		//Calculate the bounding box of the particle to minimize the number of pixels to check for depth testing and drawing
        const int minX = std::max(0, centerX - radius);
        const int maxX = std::min(width - 1, centerX + radius);
        const int minY = std::max(0, centerY - radius);
        const int maxY = std::min(height - 1, centerY + radius);

		//Draw the particle as a filled circle, performing depth testing to ensure that only the closest particle is drawn at each pixel
        for (int y = minY; y <= maxY; ++y)
        {
            uint32_t* row = framebuffer.GetRow(y);

            for (int x = minX; x <= maxX; ++x)
            {
                const int dx = x - centerX;
                const int dy = y - centerY;

                //Draw a filled circle.
                if (dx * dx + dy * dy > radius * radius)
                    continue;

				//Calculate the index of the pixel in the depth buffer to perform depth testing
                const size_t index = static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);

                //Depth test: keep the closest particle.
                if (projected.depth < m_depthBuffer[index])
                {
                    m_depthBuffer[index] = projected.depth;
                    row[x] = projected.color;
                }
            }
        }
    }
}

//Render the black hole as a filled circle in the center of the screen
void BlackHoleScene::RenderBlackHole(Framebuffer& framebuffer)
{
	//Get the dimensions of the framebuffer to determine the center and size of the black hole
    const int width = framebuffer.GetWidth();
    const int height = framebuffer.GetHeight();

    const int centerX = static_cast<int>(m_centerX);
    const int centerY = static_cast<int>(m_centerY);

    const int blackRadius = static_cast<int>(m_innerRadius);

	//Get the bounding box of the black hole to minimize the number of pixels to check for drawing
    const int minX = std::max(0, centerX - blackRadius);
    const int maxX = std::min(width - 1, centerX + blackRadius);
    const int minY = std::max(0, centerY - blackRadius);
    const int maxY = std::min(height - 1, centerY + blackRadius);

	//Draw the black hole as a filled circle by iterating over the bounding box and setting the pixel color to black if it is within the radius of the black hole
    for (int y = minY; y <= maxY; ++y)
    {
        uint32_t* row = framebuffer.GetRow(y);

        for (int x = minX; x <= maxX; ++x)
        {
            const int dx = x - centerX;
            const int dy = y - centerY;

            if (dx * dx + dy * dy <= blackRadius * blackRadius)
                row[x] = MakeColor(0, 0, 0);
        }
    }
}

//Render the scene by first clearing the framebuffer to a Grey background, then rendering the accretion disk and the black hole on top of it
void BlackHoleScene::Render(Engine& engine)
{
    Framebuffer& framebuffer = engine.m_framebuffer;

    const int width = framebuffer.GetWidth();
    const int height = framebuffer.GetHeight();

	//Grey background
    for (int y = 0; y < height; ++y)
    {
        uint32_t* row = framebuffer.GetRow(y);
        for (int x = 0; x < width; ++x)
            row[x] = MakeColor(20, 20, 20);
    }

	//First render the accretion disk, then render the black hole on top of it to ensure the black hole appears in front of the disk
    RenderAccretionDisk(framebuffer);
    RenderBlackHole(framebuffer);
}