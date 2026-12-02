#pragma once
#include <cmath>
#include "Texture.h"
#include "Rendering/Framebuffer.h"

struct Glyph
{
	int x = 0;       //Texture X position
	int y = 0;       //Texture Y position
	int width = 0;   //Width of the character
    int height = 0;  //Height of the character
	int advance = 0; //Distance between the current character and the next character
};

class BitmapFont
{
public:
    //Loads the bitmap font texture
    bool Load(const char* filepath);

	void InitializeGlyphs();

    //Draws text into the framebuffer
    void DrawText(Framebuffer& framebuffer, const char* text, int x, int y, int scale, uint32_t color, float angle);

private:
    Texture m_texture;

	Glyph m_glyphs[128];
};