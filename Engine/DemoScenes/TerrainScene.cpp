#include "TerrainScene.h"
#include "Core/Engine.h"

#include "Math/Frustum.h"
#include "Rendering/LambertShader.h"
#include "Scene/TerrainPalette.h"
#include <chrono>
#include <cmath>
#include <cstdio>

void TerrainScene::OnEnter(Engine& engine)
{
    m_step = 0;
    m_time = 0.0;
    engine.SetMouseLook(false);
    engine.m_sceneCameraEnabled = false;

    for (int step = 0; step < TerrainDemo::StepCount; ++step)
    {
        if (m_terrains[step].mesh.positions.empty())
        {
            Generate(engine, m_terrains[step], step);
        }
    }

    Frame(engine);
    UpdateCamera(engine);
}

void TerrainScene::Frame(Engine& engine)
{
    const TerrainData& terrain = m_terrains[m_step];
    const TerrainSettings& settings = terrain.settings;
    const float size = glm::max(settings.cellsX, settings.cellsZ) * settings.cellSize;
    const float aspect = static_cast<float>(engine.m_framebuffer.GetWidth()) / engine.m_framebuffer.GetHeight();
    const float farPlane = glm::max(100.0f, size * 5.0f + settings.heightScale * 2.0f);

    Camera& camera = engine.m_camera;
    camera.SetProjectionType(Camera::ProjectionType::Perspective);
    camera.SetPerspective(60.0f, aspect, 0.1f, farPlane);
    camera.SetOrthographic(-size * aspect, size * aspect, -size, size, 0.1f, farPlane);
    camera.SetUp(glm::vec3(0, 1, 0));
}

void TerrainScene::Update(Engine& engine, float deltaTime)
{
    m_time += glm::max(deltaTime, 0.0f);
    if (m_time >= TerrainDemo::StepSeconds)
    {
        const int steps = static_cast<int>(std::fmod(std::floor(m_time / TerrainDemo::StepSeconds),
            static_cast<double>(TerrainDemo::StepCount)));
        m_step = (m_step + steps) % TerrainDemo::StepCount;
        m_time = std::fmod(m_time, TerrainDemo::StepSeconds);
        Frame(engine);
    }
    UpdateCamera(engine);
}

float TerrainScene::GroundHeight(float x, float z) const
{
    const TerrainData& terrain = m_terrains[m_step];
    const TerrainSettings& settings = terrain.settings;

    const float gridX = glm::clamp(x / settings.cellSize + settings.cellsX * 0.5f, 0.0f, static_cast<float>(settings.cellsX));
    const float gridZ = glm::clamp(z / settings.cellSize + settings.cellsZ * 0.5f, 0.0f, static_cast<float>(settings.cellsZ));

    const int column = glm::min(static_cast<int>(gridX), settings.cellsX - 1);
    const int row = glm::min(static_cast<int>(gridZ), settings.cellsZ - 1);

    const float u = gridX - column;
    const float v = gridZ - row;

    const int stride = settings.cellsX + 1;
    const int a = row * stride + column;

    const float h00 = terrain.mesh.positions[a].y;
    const float h10 = terrain.mesh.positions[a + 1].y;
    const float h01 = terrain.mesh.positions[a + stride].y;
    const float h11 = terrain.mesh.positions[a + stride + 1].y;

    if (u + v <= 1.0f)
    {
        return h00 + u * (h10 - h00) + v * (h01 - h00);
    }

    return h11 + (1.0f - u) * (h01 - h11) + (1.0f - v) * (h10 - h11);
}

void TerrainScene::UpdateCamera(Engine& engine)
{
    const TerrainSettings& settings = m_terrains[m_step].settings;
    const float size = glm::max(settings.cellsX, settings.cellsZ) * settings.cellSize;
    const float t = glm::smoothstep(0.0f, 1.0f, static_cast<float>(m_time / TerrainDemo::StepSeconds));
    const bool mountains = m_step == 1;

    const glm::vec3 p0(-0.55f, 0.45f, 0.65f);
    const glm::vec3 p1(-0.30f, mountains ? 0.22f : 0.12f, 0.10f);
    const glm::vec3 p2(0.20f, mountains ? 0.35f : 0.12f, -0.25f);
    const glm::vec3 p3 = mountains ? glm::vec3(0.65f, 0.65f, 0.55f) : glm::vec3(0.40f, 0.25f, -0.40f);

    const float s = 1.0f - t;
    glm::vec3 position = size * (s * s * s * p0 + 3.0f * s * s * t * p1 + 3.0f * s * t * t * p2 + t * t * t * p3);
    position.y = glm::max(position.y, GroundHeight(position.x, position.z) + 2.0f);

    glm::vec3 target = size * glm::mix(glm::vec3(-0.10f, 0.0f, 0.0f), glm::vec3(0.10f, 0.0f, -0.10f), t);
    target.y = GroundHeight(target.x, target.z);
    engine.m_camera.SetPosition(position);
    engine.m_camera.SetDirection(glm::normalize(target - position));
}

void TerrainScene::Render(Engine& engine)
{
    const TerrainData& terrain = m_terrains[m_step];
    const glm::mat4 modelViewProjection = engine.ViewProjection();
    const glm::mat3 normalMatrix(1.0f);
    const LambertShader shader(engine.m_light, Engine::AMBIENT);

    engine.BeginTileFrame();

    if (Frustum::FromMatrix(modelViewProjection).IsBoxInside(terrain.bounds))
    {
        const std::vector<uint32_t>& indices = terrain.mesh.indices;
        for (size_t i = 0; i + 2 < indices.size(); i += 3)
        {
            engine.DrawWorldTriangle(terrain.vertices[indices[i]], terrain.vertices[indices[i + 1]], terrain.vertices[indices[i + 2]],  modelViewProjection, normalMatrix, shader);
        }
    }

    else
    {
        ++engine.m_stats.culledObjects;
    }

    engine.EndTileFrame();
}

void TerrainScene::OnExit(Engine& engine)
{
    engine.m_sceneStatus.clear();
    engine.m_sceneCameraEnabled = true;
    engine.SetMouseLook(false);
}

void TerrainScene::Generate(Engine& engine, TerrainData& terrain, int step)
{
    terrain.settings = TerrainDemo::Settings(step);
    const auto start = std::chrono::steady_clock::now();
    terrain.mesh = TerrainGenerator::Generate(terrain.settings, &engine.m_threadPool);
    terrain.vertices.clear();
    terrain.vertices.reserve(terrain.mesh.positions.size());
    terrain.bounds = BoundingBox::Empty();
    
    for (size_t i = 0; i < terrain.mesh.positions.size(); ++i)
    {
        terrain.bounds.Expand(terrain.mesh.positions[i]);
        const glm::vec3 color = TerrainPalette::Color(terrain.mesh.positions[i].y, terrain.mesh.normals[i]);
        terrain.vertices.push_back({ terrain.mesh.positions[i], { color, terrain.mesh.uvs[i], terrain.mesh.normals[i] } });
    }

    terrain.generationMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
}
