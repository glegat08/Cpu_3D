#pragma once

#include "Scene/Scene.h"
#include "Resources/BitmapFont.h"

class TextScene : public Scene
{
public:
    //Prepares the intro scene
    void OnEnter(Engine& engine) override;

    //Updates the intro anim
    void Update(Engine& engine, float deltaTime) override;

    void Render(Engine& engine) override;

    void OnKeyDown(Engine& engine, SDL_Keycode key) override;

    void OnExit(Engine& engine) override;

private:
    enum class TextState
    {
        Writing,
        Holding,
        Clearing
    };

    const char* m_messages[100];

    int m_messageCount;
    int m_currentMessage;

    int m_visibleCharacters;
    float m_letterTimer;

    float m_messageTimer;

    float m_letterDelay = 0.08f;
    float m_displayDuration = 2.5f;
    float m_clearDuration = 0.8f;

    TextState m_textState;

    BitmapFont m_font;

    float m_time = 0.0f;
    float m_promptTimer = 0.0f;

    bool m_showPrompt = true;
    bool m_fontLoaded = false;
};