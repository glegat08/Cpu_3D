#include "DemoTimeline.h"

#include "Scene/SceneManager.h"
#include "Core/Engine.h"

//Adds a scene and its duration to the sequence
void DemoTimeline::AddScene(std::size_t sceneIndex, float duration)
{
    if (duration <= 0.0f)
        return;

    SceneData sdata;
    sdata.sceneIndex = sceneIndex;
    sdata.duration = duration;

    m_sdata.push_back(sdata);
}

//Starts the demo sequence from the beginning
void DemoTimeline::Start(Engine& engine, SceneManager& sceneManager)
{
    if (m_sdata.empty())
        return;

    m_currentSData = 0;
    m_sdataTime = 0.0f;
    m_isPlaying = true;

    sceneManager.SetScene(m_sdata[m_currentSData].sceneIndex, engine);
}

//Advances the current scene and switches when its duration expires
void DemoTimeline::Update(Engine& engine, SceneManager& sceneManager, float deltaTime)
{
    if (!m_isPlaying || m_sdata.empty())
        return;

    m_sdataTime += deltaTime;
   
    while (m_sdataTime >= m_sdata[m_currentSData].duration)
    {
        m_sdataTime -= m_sdata[m_currentSData].duration;

        ++m_currentSData;

        // The sequence has finished.
        if (m_currentSData >= m_sdata.size())
        {
            m_currentSData = m_sdata.size() - 1;
            m_isPlaying = false;
            return;
        }

        sceneManager.SetScene(m_sdata[m_currentSData].sceneIndex, engine);
    }
}

//Stops automatic scene switching
void DemoTimeline::Stop()
{
    m_isPlaying = false;
}

//Returns whether the timeline is playing
bool DemoTimeline::IsPlaying() const
{
    return m_isPlaying;
}