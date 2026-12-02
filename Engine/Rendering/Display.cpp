#include "Display.h"
#include "Framebuffer.h"
#include <SDL3/SDL.h>

// Releases the SDL renderer and texture.
Display::~Display()
{
	Shutdown();
}

// Creates the SDL renderer and the texture that receives the framebuffer.
bool Display::Init(SDL_Window* window, int width, int height)
{
	m_renderer = SDL_CreateRenderer(window, nullptr);
	if (!m_renderer)
	{
		SDL_Log("SDL_CreateRenderer: %s", SDL_GetError());
		return false;
	}

	m_texture = SDL_CreateTexture(m_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
	if (!m_texture)
	{
		SDL_Log("SDL_CreateTexture: %s", SDL_GetError());
		return false;
	}

	SDL_SetTextureScaleMode(m_texture, SDL_SCALEMODE_NEAREST);
	return true;
}

// Destroys the texture and the SDL renderer.
void Display::Shutdown()
{
	if (m_texture)
	{
		SDL_DestroyTexture(m_texture);
		m_texture = nullptr;
	}

	if (m_renderer)
	{
		SDL_DestroyRenderer(m_renderer);
		m_renderer = nullptr;
	}
}

// Uploads the framebuffer to the texture and shows it in the window.
void Display::Present(const Framebuffer& framebuffer)
{
	SDL_UpdateTexture(m_texture, nullptr, framebuffer.Pixels(), framebuffer.Pitch());
	SDL_RenderClear(m_renderer);
	SDL_RenderTexture(m_renderer, m_texture, nullptr, nullptr);
	SDL_RenderPresent(m_renderer);
}
