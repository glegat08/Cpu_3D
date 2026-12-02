#pragma once

#include <vector>
#include <cstddef>

class Engine;
class SceneManager;

class DemoTimeline
{
public:
    struct SceneData
    {
        std::size_t sceneIndex;
        float duration;
    };

    void AddScene(std::size_t sceneIndex, float duration);

    void Start(Engine& engine, SceneManager& sceneManager);

    void Update(Engine& engine, SceneManager& sceneManager, float deltaTime);

    void Stop();

    bool IsPlaying() const;

private:
    std::vector<SceneData> m_sdata;
    std::size_t m_currentSData = 0;
    float m_sdataTime = 0.0f;

    bool m_isPlaying = false;
};