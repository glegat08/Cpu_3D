#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "Color.h"
#include "AlignedAllocator.h"
#include "PixelRect.h"

class Framebuffer
{
public:
	// Allocates the color and depth buffers at the given size.
	Framebuffer(int width, int height);

	// Returns the width in pixels.
	int GetWidth() const;

	// Returns the height in pixels.
	int GetHeight() const;

	// Returns the size of one row in bytes.
	int Pitch() const;

	// Tells whether the pixel is inside the image.
	bool Contains(int x, int y) const;

	// Fills the whole image with a color.
	void ClearColor(uint32_t color);

	// Fills the whole image with a predefined color.
	void ClearColor(Color color);

	// Resets the whole depth buffer to the far plane.
	void ClearDepth();

	// Fills a rectangle with a color and resets its depth to the far plane.
	void ClearRect(const PixelRect& rect, uint32_t color);

	// Writes a pixel color if the pixel is inside the image.
	void SetPixel(int x, int y, uint32_t color);

	// Writes a predefined color to a pixel if it is inside the image.
	void SetPixel(int x, int y, Color color);

	// Reads the color of a pixel.
	uint32_t GetPixel(int x, int y) const;

	// Gives access to the whole image for display.
	const uint32_t* Pixels() const;

	// Returns the start of an image row.
	uint32_t* GetRow(int y);

	// Returns the start of a depth buffer row.
	float* GetDepthRow(int y);

	// Keeps the fragment if it is closer than the stored depth.
	bool TestAndSetDepth(int x, int y, float z);

	// Packs four channels into a 32-bit ARGB color.
	static uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255);

private:
	// Converts pixel coordinates to an index into the buffers.
	size_t Index(int x, int y) const;

	static constexpr size_t CACHE_LINE = 64;

	int m_width;
	int m_height;
	std::vector<uint32_t, AlignedAllocator<uint32_t, CACHE_LINE>> m_color;
	std::vector<float, AlignedAllocator<float, CACHE_LINE>> m_depth;
};
