#include "SceneManager.h"

#include <utility>

// Takes ownership of a scene and appends it to the list.
void SceneManager::AddScene(std::unique_ptr<Scene> scene)
{
    if (scene)
        m_scenes.push_back(std::move(scene));
}

// Leaves the active scene and enters the one at index, false if there is none.
bool SceneManager::SetScene(std::size_t index, Engine& engine)
{
    if (index >= m_scenes.size())
        return false;

    if (index == m_currentIndex)
        return true;

    if (m_currentIndex < m_scenes.size())
        m_scenes[m_currentIndex]->OnExit(engine);

    m_currentIndex = index;
    m_scenes[m_currentIndex]->OnEnter(engine);

    return true;
}

// Advances the active scene by the elapsed time.
void SceneManager::Update(Engine& engine, float deltaTime)
{
    if (m_currentIndex < m_scenes.size())
        m_scenes[m_currentIndex]->Update(engine, deltaTime);
}

// Draws the active scene.
void SceneManager::Render(Engine& engine)
{
    if (m_currentIndex < m_scenes.size())
        m_scenes[m_currentIndex]->Render(engine);
}

// Passes a pressed key to the active scene.
void SceneManager::OnKeyDown(Engine& engine, SDL_Keycode key)
{
    if (m_currentIndex < m_scenes.size())
        m_scenes[m_currentIndex]->OnKeyDown(engine, key);
}

// Leaves the active scene so none is active.
void SceneManager::Shutdown(Engine& engine)
{
    if (m_currentIndex < m_scenes.size())
        m_scenes[m_currentIndex]->OnExit(engine);

    m_currentIndex = static_cast<std::size_t>(-1);
}
