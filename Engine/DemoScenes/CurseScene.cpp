

#include "CurseScene.h"
#include "Core/Engine.h"
#include "Rendering/Framebuffer.h"

#include <SDL3/SDL.h>

#include <cstring>

//Loads the GIF and the bitmap font
void CurseScene::OnEnter(Engine& engine)
{
    m_time = 0.0f;
    m_letterTimer = 0.0f;
    m_visibleCharacters = 0;

    engine.m_framebuffer.ClearColor(Framebuffer::PackColor(0, 0, 0));

    m_gifPlayer.Load("Assets/chien.gif");
    m_gifPlayer.Play();

    m_fontLoaded = m_font.Load("Assets/Fonts/font.bmp");

    if (!m_fontLoaded)
        SDL_Log("Failed to load bitmap font.");
}

//Updates the GIF and the text animation
void CurseScene::Update(Engine& engine, float deltaTime)
{
    m_time += deltaTime;

    //Update the GIF animation
    m_gifPlayer.Update(deltaTime);

    //Start writing the text after 5 seconds
    if (m_time >= m_textStartTime && m_fontLoaded)
    {
        const char* message = "CURSING TIMEEEE";

        const int messageLength = static_cast<int>(strlen(message));

        //Write the message character by character
        m_letterTimer += deltaTime;

        while (m_letterTimer >= m_letterDelay)
        {
            m_letterTimer -= m_letterDelay;

            if (m_visibleCharacters < messageLength)
                m_visibleCharacters++;
            else
                break;
        }
    }
}

//Renders the GIF and the text on top of it
void CurseScene::Render(Engine& engine)
{
    Framebuffer& framebuffer = engine.m_framebuffer;

    //Render the GIF first
    m_gifPlayer.Render(framebuffer);

    if (!m_fontLoaded || m_time < m_textStartTime)
        return;

    const char* message = "CURSING TIMEEEE";

    char visibleText[128];

    int i = 0;

    //Copy only the visible characters
    while (i < m_visibleCharacters && i < 127)
    {
        visibleText[i] = message[i];
        i++;
    }

    visibleText[i] = '\0';

    const int width = framebuffer.GetWidth();
    const int height = framebuffer.GetHeight();

    const int textScale = 1;

    //Center the text horizontally
    //The bitmap font uses 8 pixels per character
    const int textWidth = static_cast<int>(strlen(message)) * 8 * textScale;

    const int textX = (width - textWidth) / 2;
    const int textY = height / 2;

    const uint32_t textColor = Framebuffer::PackColor(255, 0, 0);

    //Draw the text over the GIF.
    m_font.DrawText(
        framebuffer,
        visibleText,
        textX,
        textY,
        textScale,
        textColor,
        0);
}

//Handles keyboard input
void CurseScene::OnKeyDown(Engine& engine, SDL_Keycode key)
{
}
