#pragma once
#include "Rendering/Framebuffer.h"
#include <cstdint>

struct Particle
{
	float x, y, z;
	float vx, vy, vz;

	float life = 0.0f;
	float maxLife = 1.0f;

	float size = 1.0f;

	uint8_t R = 255;
	uint8_t G = 255;
	uint8_t B = 255;
};