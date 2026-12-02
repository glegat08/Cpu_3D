#pragma once

class Framebuffer;

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;

class Display
{
public:
	Display() = default;

	// Releases the SDL renderer and texture.
	~Display();

	Display(const Display&) = delete;
	Display& operator=(const Display&) = delete;

	// Creates the SDL renderer and the texture that receives the framebuffer.
	bool Init(SDL_Window* window, int width, int height);

	// Destroys the texture and the SDL renderer.
	void Shutdown();

	// Uploads the framebuffer to the texture and shows it in the window.
	void Present(const Framebuffer& framebuffer);

private:
	SDL_Renderer* m_renderer = nullptr;
	SDL_Texture* m_texture = nullptr;
};