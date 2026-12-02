#include "TextScene.h"
#include "Core/Engine.h"

#include <SDL3/SDL.h>

#include <cstring>

//Prepares the intro scene
void TextScene::OnEnter(Engine& engine)
{
    m_time = 0.0f;

    m_messages[0] = "CPU DEMO SCENE";
    m_messages[1] = "PRESENTED BY RNG";
    m_messages[2] = "IT'S GONNA BLOW YOUR";
	m_messages[3] = "MIND";
	m_messages[4] = "READY?";
	m_messages[5] = "LETS GO";

    m_messageCount = 6;
    m_currentMessage = 0;

    m_visibleCharacters = 0;
    m_letterTimer = 0.0f;
    m_messageTimer = 0.0f;

    m_textState = TextState::Writing;

    m_fontLoaded = m_font.Load("Assets/Fonts/font.bmp");

    if (!m_fontLoaded)
        SDL_Log("Failed to load bitmap font.");
}

//Updates the intro animation
void TextScene::Update(Engine& engine, float deltaTime)
{
    m_time += deltaTime;

    switch (m_textState)
    {
		//Writes the current message character by character
        case TextState::Writing:
        {
            m_letterTimer += deltaTime;

            while (m_letterTimer >= m_letterDelay)
            {
                m_letterTimer -= m_letterDelay;

				//If there are still characters left to display, increase the visible character count
                if (m_visibleCharacters < strlen(m_messages[m_currentMessage]))
                {
                    m_visibleCharacters++;
                }
                else
                {
                    m_textState = TextState::Holding;
                    m_messageTimer = 0.0f;
                    break;
                }
            }

            break;
        }

		//Hold the message on the screen for a certain duration before clearing it
        case TextState::Holding:
        {
            m_messageTimer += deltaTime;

            if (m_messageTimer >= m_displayDuration)
            {
                m_textState = TextState::Clearing;
                m_messageTimer = 0.0f;
            }

            break;
        }

        //Clears the message from the screen
        case TextState::Clearing:
        {
            m_messageTimer += deltaTime;

            if (m_messageTimer >= m_clearDuration)
            {
                m_currentMessage++;

                //All messages have been displayed, restart from the first message
                if (m_currentMessage >= m_messageCount)
                    m_currentMessage = 0;

                m_visibleCharacters = 0;
                m_letterTimer = 0.0f;
                m_messageTimer = 0.0f;

                m_textState = TextState::Writing;
            }

            break;
        }
    }
}

//Renders the intro
void TextScene::Render(Engine& engine)
{
    if (!m_fontLoaded)
        return;

    Framebuffer& framebuffer = engine.m_framebuffer;

    const int width = framebuffer.GetWidth();
    const int height = framebuffer.GetHeight();

    int textX = 180;
    int textY = (height / 2) - 30;
    int textScale = 2;
    int angle = 0;

    float radians = angle * 3.14159265f / 180.0f;

    float cosAngle = cosf(radians);
    float sinAngle = sinf(radians);

	//Clear the framebuffer to black before rendering the text
    framebuffer.ClearColor(Framebuffer::PackColor(0, 0, 0));

	//Keep rendering the current message until it is cleared
    if (m_textState == TextState::Clearing)
        return;

    const char* message = m_messages[m_currentMessage];

    char visibleText[128];

    int i = 0;

    while (i < m_visibleCharacters && i < 127)
    {
        visibleText[i] = message[i];
        i++;
    }

    visibleText[i] = '\0';

    uint32_t textColor = Framebuffer::PackColor(255, 255, 255);

    //We can do a switch case after 
	if (m_currentMessage == 0)
	{
		textColor = Framebuffer::PackColor(255, 255, 0);
	}

    if (m_currentMessage == 1)
    {
        textColor = Framebuffer::PackColor(255, 0, 0);
    }

	if (m_currentMessage == 2)
	{
		textX = 150;
		textColor = Framebuffer::PackColor(0, 255, 0);
	}

	if (m_currentMessage == 3)
	{
        angle = m_time * 180.0f;
        textX = 220;
		textY = height / 2 + static_cast<int>(std::sin(m_time * 3.0f) * 30.0f);
        textScale = 5;
		m_letterDelay = 0.2f;
		textColor = Framebuffer::PackColor(0, 0, 255);
	}

	if (m_currentMessage == 4)
	{
		textX = 210;
		textScale = 5;
		m_letterDelay = 0.2f;
		textColor = Framebuffer::PackColor(255, 0, 255);
	}

	if (m_currentMessage == 5)
	{
		textX = 150;
		textScale = m_time * 0.22f;
        textY += static_cast<int>(std::sin(m_time * 3.0f) * 30.0f);
		m_letterDelay = 0.08f;
		textColor = Framebuffer::PackColor(0, 255, 255);
	}

    m_font.DrawText(framebuffer, visibleText, textX, textY, textScale, textColor, angle);
}

void TextScene::OnKeyDown(Engine& engine, SDL_Keycode key)
{
}

void TextScene::OnExit(Engine& engine)
{
    m_time = 0.0f;
}