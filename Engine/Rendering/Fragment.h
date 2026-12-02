#pragma once

#include "Vertex.h"

struct Fragment
{
    int x;
    int y;
    Varyings varyings;

	//UV derivatives for mipmapping
    float dudx = 0.0f;
    float dvdx = 0.0f;
    float dudy = 0.0f;
    float dvdy = 0.0f;
};