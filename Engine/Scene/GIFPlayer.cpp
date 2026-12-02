#include "GIFPlayer.h"

#include "Rendering/Framebuffer.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <algorithm>

GIFPlayer::~GIFPlayer()
{
    Stop();
}

//Loads all GIF frames into memory
bool GIFPlayer::Load(const std::string& path)
{
    Stop();
    m_frames.clear();

    IMG_Animation* animation = IMG_LoadAnimation(path.c_str());

    if (!animation)
    {
        SDL_Log("Failed to load GIF: %s", SDL_GetError());
        return false;
    }

    m_width = animation->w;
    m_height = animation->h;

    for (int i = 0; i < animation->count; ++i)
    {
        SDL_Surface* source = animation->frames[i];

        //Convert every frame to a known pixel format
        SDL_Surface* converted =
            SDL_ConvertSurface(source, SDL_PIXELFORMAT_RGBA32);

        if (!converted)
        {
            IMG_FreeAnimation(animation);
            m_frames.clear();
            return false;
        }

        Frame frame;

        frame.pixels.resize(m_width * m_height);

        //Convert the frame pixels to the framebuffer format
        if (SDL_LockSurface(converted))
        {
            const uint8_t* pixels = static_cast<const uint8_t*>(converted->pixels);

            for (int y = 0; y < m_height; ++y)
            {
                for (int x = 0; x < m_width; ++x)
                {
                    const int index = y * converted->pitch + x * 4;

                    const uint8_t r = pixels[index + 0];
                    const uint8_t g = pixels[index + 1];
                    const uint8_t b = pixels[index + 2];
                    const uint8_t a = pixels[index + 3];

                    frame.pixels[y * m_width + x] = Framebuffer::PackColor(r, g, b, a);
                }
            }

            SDL_UnlockSurface(converted);
        }
        else
        {
            SDL_DestroySurface(converted);
            IMG_FreeAnimation(animation);
            m_frames.clear();
            return false;
        }

        //GIF frame delays are expressed in milliseconds
        frame.duration = std::max(animation->delays[i] / 1000.0f, 0.01f);

        m_frames.push_back(std::move(frame));

        SDL_DestroySurface(converted);
    }

    IMG_FreeAnimation(animation);

    m_currentFrame = 0;
    m_elapsedTime = 0.0f;

    return !m_frames.empty();
}

//Advances the animation according to the frame durations
void GIFPlayer::Update(float deltaTime)
{
    if (!m_isPlaying || m_frames.empty())
        return;

    m_elapsedTime += deltaTime;

    while (m_elapsedTime >= m_frames[m_currentFrame].duration)
    {
        m_elapsedTime -= m_frames[m_currentFrame].duration;

        m_currentFrame++;

        //Restart the animation when reaching the last frame
        if (m_currentFrame >= static_cast<int>(m_frames.size()))
            m_currentFrame = 0;
    }
}

//Draws the current frame centered in the framebuffer
void GIFPlayer::Render(Framebuffer& framebuffer)
{
    if (m_frames.empty())
        return;

    const Frame& frame = m_frames[m_currentFrame];
    const int screenWidth = framebuffer.GetWidth();
    const int screenHeight = framebuffer.GetHeight();

    const int startX = (screenWidth - m_width) / 2;
    const int startY = (screenHeight - m_height) / 2;

    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            const int screenX = startX + x;
            const int screenY = startY + y;

            if (screenX < 0 || screenX >= screenWidth || screenY < 0 || screenY >= screenHeight)
                continue;

            const uint32_t color = frame.pixels[y * m_width + x];

            //Adapt this access to your Framebuffer pixel buffer
            framebuffer.SetPixel(screenX, screenY, color);
        }
    }
}

//Starts or resumes the animation
void GIFPlayer::Play()
{
    if (!m_frames.empty())
        m_isPlaying = true;
}

//Stops the animation and resets it to the first frame
void GIFPlayer::Stop()
{
    m_isPlaying = false;
    m_currentFrame = 0;
    m_elapsedTime = 0.0f;
}