#pragma once

#include <cstdint>
#include <vector>

#include "Rendering/ThreadStats.h"

struct Stats
{
    float frameMs = 0.0f;
    int culledObjects = 0;
    int submittedTriangles = 0;
    int rasterizedTriangles = 0;
    std::vector<ThreadStats> threads;

    // Starts a new frame: zeroes the counters and forgets the threads of the previous one.
    void Reset();

    // Copies the per-thread counters and the rasterized triangle count of the frame a renderer just drew.
    void Collect(const std::vector<ThreadStats>& renderThreads, int rasterizedCount);

    // Adds up the counters of every render thread.
    ThreadStats Total() const;

    // Prints the counters of the frame, thread by thread, to the console.
    void Log() const;
};
