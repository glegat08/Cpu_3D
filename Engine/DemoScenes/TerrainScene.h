#pragma once

#include <vector>
#include <array>

#include "Math/BoundingBox.h"
#include "Scene/Scene.h"
#include "Scene/Mesh.h"
#include "Rendering/Vertex.h"
#include "Scene/TerrainGenerator.h"
#include "Demo/TerrainDemo.h"

class TerrainScene : public Scene
{
public:

    void OnEnter(Engine& engine) override;

    void Update(Engine& engine, float deltaTime) override;

    void Render(Engine& engine) override;

    void OnExit(Engine& engine) override;

private:

    struct TerrainData
    {
        TerrainSettings settings;
        Mesh mesh;
        std::vector<ModelVertex> vertices;
        BoundingBox bounds = BoundingBox::Empty();
        float generationMs = 0.0f;
    };

    void Generate(Engine& engine, TerrainData& terrain, int step);
    void Frame(Engine& engine);
    void UpdateCamera(Engine& engine);
    float GroundHeight(float x, float z) const;

    int m_step = 0;
    double m_time = 0.0;
    std::array<TerrainData, TerrainDemo::StepCount> m_terrains;
};
