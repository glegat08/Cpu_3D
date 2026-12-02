#include "MWormholeScene.h"

#include "Core/Engine.h"
#include "Rendering/Framebuffer.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>

namespace
{
    constexpr float PI = 3.14159265f;
    constexpr float TWO_PI = 2.0f * PI;
    const uint32_t BACKGROUND = Framebuffer::PackColor(2, 1, 10);

    // Raises a value to the 8th power.
    float Pow8(float value)
    {
        const float squared = value * value;
        const float fourth = squared * squared;
        return fourth * fourth;
    }

    uint32_t MakeColor(float r, float g, float b)
    {
        const auto toByte = [](float value) -> uint8_t
            {
                return static_cast<uint8_t>(
                    std::clamp(value, 0.0f, 255.0f));
            };

        return Framebuffer::PackColor(toByte(r), toByte(g), toByte(b), 255);
    }
}

// Restarts the 30-second sequence and sizes the per-thread counters.
void MWormholeScene::OnEnter(Engine& engine)
{
    m_time = 0.0f;
    m_threadStats.assign(engine.m_threadPool.GetThreadCount(), ThreadStats());
}

// Advances the sequence by the elapsed time and loops it every 30 seconds.
void MWormholeScene::Update(Engine& engine, float deltaTime)
{
    constexpr float DEMO_DURATION = 30.0f;

    m_time += deltaTime;

    if (m_time >= DEMO_DURATION)
        m_time = std::fmod(m_time, DEMO_DURATION);
}

void MWormholeScene::Render(Engine& engine)
{
	Framebuffer& framebuffer = engine.m_framebuffer;

	//Parameters for the vortex rendering

	const float time = m_time;

    //Get the dim of the framebuffer
	const float width = framebuffer.GetWidth();
	const float height = framebuffer.GetHeight();
	//Get the center of the framebuffer
	const float centerX = width / 2.0f;
	const float centerY = height / 2.0f;
	//Get the scale of the framebuffer, it is theminimum of width and height
	const float scale = std::min(width, height);

    // Default colors
	float tunnelScale = 1.0f;
	float spiralStrenght = 3.0f;
	float angleFactor = 2.0f;


    float baseR = 40.0f;
    float baseG = 20.0f;
    float baseB = 255.0f;

    float shockR = 255.0f;
    float shockG = 20.0f;
    float shockB = 20.0f;

    if (time < 5.0f)
    {
        baseR = 40.0f;
        baseG = 20.0f;
        baseB = 255.0f;

        shockR = 255.0f;
        shockG = 20.0f;
        shockB = 20.0f;
    }
    else if (time < 10.0f)
    {
        angleFactor = 4.0f;
        spiralStrenght = 5.0f;
        tunnelScale = 1.5f;
        baseR = 0.0f;
        baseG = 180.0f;
        baseB = 255.0f;

        shockR = 255.0f;
        shockG = 255.0f;
        shockB = 255.0f;
    }
    else if (time < 15.0f)
    {
        angleFactor = 8.0f;
        spiralStrenght = 10.0f;
		tunnelScale = 2.0f;
        baseR = 20.0f;
        baseG = 255.0f;
        baseB = 80.0f;

        shockR = 255.0f;
        shockG = 220.0f;
        shockB = 20.0f;
    }
    else if (time < 20.0f)
    {
        angleFactor = 16.0f;
        spiralStrenght = 15.0f;
		tunnelScale = 2.5f;
        baseR = 255.0f;
        baseG = 100.0f;
        baseB = 10.0f;

        shockR = 255.0f;
        shockG = 255.0f;
        shockB = 50.0f;
    }
    else if (time < 25.0f)
    {
        angleFactor = 25.0f;
        spiralStrenght = 20.0f;
        tunnelScale = 3.0f;
        baseR = 255.0f;
        baseG = 20.0f;
        baseB = 150.0f;

        shockR = 255.0f;
        shockG = 100.0f;
        shockB = 255.0f;
    }
    else if (time < 30.0f)
    {
        angleFactor = 35.0f;
        spiralStrenght = 25.0f;
        tunnelScale = 3.5f;
        baseR = 180.0f;
        baseG = 200.0f;
        baseB = 255.0f;

        shockR = 20.0f;
        shockG = 100.0f;
        shockB = 255.0f;
    }



    const auto renderRow = [&](int y, int thread)
    {
        const auto start = std::chrono::steady_clock::now();
        uint32_t* row = framebuffer.GetRow(y);
        for (int x = 0; x < width; ++x)
        {
            //Position relative to the center
            const float dx = (x - centerX) / scale * tunnelScale + glm::cos(time) * 0.74f;
            const float dy = (y - centerY) / scale * tunnelScale + glm::sin(time * 0.87f) * 0.45f;

            //Polar coordinates
            const float radius = std::sqrt(dx * dx + dy * dy);
            const float angle = std::atan2(dy, dx);

            // Spiral pattern
            const float spiral = angle * spiralStrenght + radius - time;

			//Radius should not be zero to avoid division by zero
            const float safeRadius = std::max(radius, 0.001f);
            float z = 1.0f / safeRadius;
			float edge = glm::fract(z + time * 5.0f + spiral / PI*0.5f);

            //Light intensity

			const float SMOOTHNESS = 0.05f;
            float edge0 = 0.3f + glm::sin(angle * angleFactor) * 0.2f;
            float edge1 = 0.7f + glm::sin(angle * angleFactor) * 0.2f;

            float intensity = glm::clamp(radius, 0.0f, 1.0f) * glm::smoothstep(edge0 - SMOOTHNESS, edge0 + SMOOTHNESS, edge) * glm::smoothstep(edge1 + SMOOTHNESS, edge1 - SMOOTHNESS, edge);
            
			//Additional effects

			//Shockwave effect
			//Get the radius of the shockwave based on time

            //WE KEEP THIS FOR OUR WTF EFFECTS
			/*const float waveRadius = glm::fract(time / 1.5f);
			const float shockWave = glm::clamp(radius, 0.0f, 1.0f) * glm::smoothstep(waveRadius - SMOOTHNESS, waveRadius + SMOOTHNESS, radius) * glm::smoothstep(0.5f + SMOOTHNESS, 0.5f - SMOOTHNESS, radius);*/

            const float waveRadius = glm::fract(time) * 0.5f;
            //float shockWave = glm::clamp(radius, 0.0f, 1.0f) * glm::smoothstep(waveRadius - SMOOTHNESS, waveRadius + SMOOTHNESS, radius) * glm::smoothstep(waveRadius + SMOOTHNESS, waveRadius - SMOOTHNESS, radius);
            //shockWave *= 10.0f;

            float shockWave = glm::fract(z * 0.1f + time) * 2.0f;
			float shockWaveIntensity = glm::clamp(radius, 0.0f, 1.0f) * glm::smoothstep(shockWave - SMOOTHNESS, shockWave + SMOOTHNESS, radius) * glm::smoothstep(shockWave + SMOOTHNESS, shockWave - SMOOTHNESS, radius);

			shockWaveIntensity *= 10.0f;

			//Rim effect
            const float rimWidth = 0.05f;

            //Detect the edges of the tunnel rings
            const float rim1 = (1.0f - glm::smoothstep(rimWidth, rimWidth + SMOOTHNESS, std::abs(edge - edge0))) * glm::clamp(radius, 0.0f, 1.0f);

            const float rim2 = (1.0f - glm::smoothstep(rimWidth, rimWidth + SMOOTHNESS, std::abs(edge - edge1)))* glm::clamp(radius, 0.0f, 1.0f);

			//Combine the two rim effects and keep the biggest intensity
            float rim = glm::max(rim1, rim2);
            

            //Colors
            float r = baseR * intensity;
            float g = baseG * intensity;
            float b = baseB * intensity;

            //Shockwave colors
            r += shockR * shockWaveIntensity;
            g += shockG * shockWaveIntensity;
            b += shockB * shockWaveIntensity;

            // Rim color
            r += shockR * rim;
            g += shockG * rim;
            b += shockB * rim;

            //Write pixel
            row[x] = MakeColor(r, g, b);
        }
    };

    engine.m_threadPool.ParallelFor(height, std::cref(renderRow));
    engine.m_stats.Collect(m_threadStats, 0);

}

void MWormholeScene::OnKeyDown(Engine& engine, SDL_Keycode key)
{
	if (key == SDLK_R)
		m_time = 0.0f;
}