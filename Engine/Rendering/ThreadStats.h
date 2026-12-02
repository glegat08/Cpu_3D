#pragma once

#include <cstdint>

struct alignas(64) ThreadStats
{
    int tiles = 0;
    int tileTriangles = 0;
    int64_t coveredPixels = 0;
    int64_t shadedPixels = 0;
    float busyMs = 0.0f;
};
