#pragma once

#include <cstdint>
#include <vector>

#include "Framebuffer.h"
#include "PixelShader.h"
#include "Renderer.h"
#include "ThreadPool.h"
#include "ThreadStats.h"
#include "TileGrid.h"
#include "Vertex.h"

class TileRenderer
{
public:
    // Splits the target into tiles drawn by the threads of the shared pool.
    TileRenderer(Framebuffer& target, ThreadPool& pool);

    // Starts a frame: forgets the previous triangles and counters, and remembers the clear color.
    void BeginFrame(uint32_t clearColor);

    // Queues a screen triangle and adds it to the bin of every tile its bounding box touches.
    void Submit(const ScreenVertex& v0, const ScreenVertex& v1, const ScreenVertex& v2, const PixelShader& shader);

    // Prepares every queued triangle once, then clears and draws all tiles, both in parallel, and returns once the image is finished.
    void EndFrame();

    // Returns how many screen triangles were sent to the rasterizer for the current frame.
    int GetRasterizedTriangleCount() const;

    // Returns the counters of each render thread for the last drawn frame.
    const std::vector<ThreadStats>& GetThreadStats() const;

private:
    struct QueuedTriangle
    {
        ScreenVertex vertices[3];
        const PixelShader* shader;
    };

    // Prepares one block of queued triangles.
    void PrepareChunk(int chunk);

    // Clears one tile, draws its triangles in submission order limited to its pixels, and counts the work in the thread's stats.
    void RenderTile(int tile, int thread);

    Framebuffer& m_target;
    Renderer m_renderer;
    TileGrid m_grid;
    ThreadPool& m_pool;
    std::vector<ThreadStats> m_threadStats;
    uint32_t m_clearColor = 0;
    std::vector<QueuedTriangle> m_triangles;
    std::vector<Renderer::PreparedTriangle> m_prepared;
    std::vector<std::vector<uint32_t>> m_bins;
};
