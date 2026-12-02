#pragma once

#include <SDL3/SDL_keycode.h>

class Engine;

class Scene
{
public:
    virtual ~Scene() = default;

    // Prepares the scene when it becomes the active one.
    virtual void OnEnter(Engine& engine) {}

    // Advances the scene by the elapsed time.
    virtual void Update(Engine& engine, float deltaTime) = 0;

    // Draws the scene into the engine framebuffer and records its frame counters.
    virtual void Render(Engine& engine) = 0;

    // Reacts to a key pressed while the scene is active.
    virtual void OnKeyDown(Engine& engine, SDL_Keycode key) {}

    // Releases what the scene only needs while it is active.
    virtual void OnExit(Engine& engine) {}
};
