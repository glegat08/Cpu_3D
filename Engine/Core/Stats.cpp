#include "Stats.h"

#include <SDL3/SDL_log.h>

#include <algorithm>

// Starts a new frame: zeroes the counters and forgets the threads of the previous one.
void Stats::Reset()
{
    culledObjects = 0;
    submittedTriangles = 0;
    rasterizedTriangles = 0;
    threads.clear();
}

// Copies the per-thread counters and the rasterized triangle count of the frame a renderer just drew.
void Stats::Collect(const std::vector<ThreadStats>& renderThreads, int rasterizedCount)
{
    rasterizedTriangles = rasterizedCount;
    threads.assign(renderThreads.begin(), renderThreads.end());
}

// Adds up the counters of every render thread.
ThreadStats Stats::Total() const
{
    ThreadStats total;

    for (const ThreadStats& thread : threads)
    {
        total.tiles += thread.tiles;
        total.tileTriangles += thread.tileTriangles;
        total.coveredPixels += thread.coveredPixels;
        total.shadedPixels += thread.shadedPixels;
        total.busyMs += thread.busyMs;
    }

    return total;
}

// Prints the counters of the frame, thread by thread, to the console.
void Stats::Log() const
{
    SDL_Log("Frame %.3f ms | %d objects culled | %d triangles processed, %d rasterized", frameMs, culledObjects, submittedTriangles, rasterizedTriangles);

    float maxBusyMs = 0.0f;
    for (size_t i = 0; i < threads.size(); ++i)
    {
        const ThreadStats& thread = threads[i];
        maxBusyMs = std::max(maxBusyMs, thread.busyMs);

        SDL_Log("  thread %zu : %3d tiles, %4d triangles x tile, %7lld px processed, %7lld px drawn, %.3f ms",
            i, thread.tiles, thread.tileTriangles, static_cast<long long>(thread.coveredPixels),
            static_cast<long long>(thread.shadedPixels), thread.busyMs);
    }

    const ThreadStats total = Total();
    const float averageBusyMs = threads.empty() ? 0.0f : total.busyMs / threads.size();

    SDL_Log("  total    : %3d tiles, %4d triangles x tile, %7lld px processed, %7lld px drawn, %.3f ms",
        total.tiles, total.tileTriangles, static_cast<long long>(total.coveredPixels),
        static_cast<long long>(total.shadedPixels), total.busyMs);

    SDL_Log("  balance  : busiest thread %.3f ms, average %.3f ms", maxBusyMs, averageBusyMs);
}
