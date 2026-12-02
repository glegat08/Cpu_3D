#pragma once

#include <glm/glm.hpp>

class TerrainPalette
{
public:
    static glm::vec3 Color(float height, const glm::vec3& normal)
    {
        const float slope = 1.0f - glm::clamp(normal.y, 0.0f, 1.0f);

        const glm::vec3 sand(0.58f, 0.46f, 0.28f);
        const glm::vec3 grass(0.18f, 0.38f, 0.09f);
        const glm::vec3 rock(0.43f, 0.40f, 0.36f);
        const glm::vec3 snow(0.93f, 0.96f, 1.0f);

        glm::vec3 color = glm::mix(sand, grass, glm::smoothstep(-3.0f, -0.5f, height));
        color = glm::mix(color, rock, glm::smoothstep(0.1f, 0.45f, slope));
        const float snowCover = glm::smoothstep(3.5f, 6.5f, height) * (1.0f - glm::smoothstep(0.2f, 0.6f, slope));

        return glm::mix(color, snow, snowCover);
    }
};
