#pragma once

#include "Scene.h"

#include <cstddef>
#include <memory>
#include <vector>

class Engine;

class SceneManager
{
public:
    // Takes ownership of a scene and appends it to the list.
    void AddScene(std::unique_ptr<Scene> scene);

    // Leaves the active scene and enters the one at index, false if there is none.
    bool SetScene(std::size_t index, Engine& engine);

    // Advances the active scene by the elapsed time.
    void Update(Engine& engine, float deltaTime);

    // Draws the active scene.
    void Render(Engine& engine);

    // Passes a pressed key to the active scene.
    void OnKeyDown(Engine& engine, SDL_Keycode key);

    // Leaves the active scene so none is active.
    void Shutdown(Engine& engine);

private:
    std::vector<std::unique_ptr<Scene>> m_scenes;
    std::size_t m_currentIndex = static_cast<std::size_t>(-1);
};
