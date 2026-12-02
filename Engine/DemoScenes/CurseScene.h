#pragma once
#include "Scene/Scene.h"
#include "Scene/GIFPlayer.h"
#include "Resources/BitmapFont.h"

class Engine;

class CurseScene : public Scene
{
public:
    void OnEnter(Engine& engine) override;
    void Update(Engine& engine, float deltaTime) override;
    void Render(Engine& engine) override;
    void OnKeyDown(Engine& engine, SDL_Keycode key) override;

private:
    GIFPlayer m_gifPlayer;

    BitmapFont m_font;
    bool m_fontLoaded = false;

    float m_time = 0.0f;
    float m_letterTimer = 0.0f;

    int m_visibleCharacters = 0;

    const float m_textStartTime = 5.0f;
    const float m_letterDelay = 0.08f;
};