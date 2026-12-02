#include "TileRenderer.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace
{
    constexpr int PREPARE_CHUNK = 64;
}

// Splits the target into tiles drawn by the threads of the shared pool.
TileRenderer::TileRenderer(Framebuffer& target, ThreadPool& pool)
    : m_target(target)
    , m_renderer(target)
    , m_grid(target.GetWidth(), target.GetHeight())
    , m_pool(pool)
    , m_threadStats(m_pool.GetThreadCount())
    , m_bins(m_grid.GetTileCount())
{
}

// Starts a frame: forgets the previous triangles and counters, and remembers the clear color.
void TileRenderer::BeginFrame(uint32_t clearColor)
{
    m_clearColor = clearColor;
    m_triangles.clear();

    for (ThreadStats& stats : m_threadStats)
        stats = ThreadStats();

    for (std::vector<uint32_t>& bin : m_bins)
        bin.clear();
}

// Queues a screen triangle and adds it to the bin of every tile its bounding box touches.
void TileRenderer::Submit(const ScreenVertex& v0, const ScreenVertex& v1, const ScreenVertex& v2,
    const PixelShader& shader)
{
    const float minX = std::min({ v0.position.x, v1.position.x, v2.position.x });
    const float maxX = std::max({ v0.position.x, v1.position.x, v2.position.x });
    const float minY = std::min({ v0.position.y, v1.position.y, v2.position.y });
    const float maxY = std::max({ v0.position.y, v1.position.y, v2.position.y });

    const float width = static_cast<float>(m_target.GetWidth());
    const float height = static_cast<float>(m_target.GetHeight());
    if (!(maxX >= 0.0f && minX < width && maxY >= 0.0f && minY < height))
        return;

    const PixelRect pixels{
        static_cast<int>(std::floor(std::max(minX, 0.0f))),
        static_cast<int>(std::floor(std::max(minY, 0.0f))),
        static_cast<int>(std::floor(std::min(maxX, width))),
        static_cast<int>(std::floor(std::min(maxY, height)))
    };

    PixelRect tiles;
    if (!m_grid.GetTileRange(pixels, tiles))
        return;

    const uint32_t index = static_cast<uint32_t>(m_triangles.size());
    m_triangles.push_back({ { v0, v1, v2 }, &shader });

    for (int row = tiles.minY; row <= tiles.maxY; ++row)
    {
        for (int column = tiles.minX; column <= tiles.maxX; ++column)
            m_bins[row * m_grid.GetColumns() + column].push_back(index);
    }
}

// Prepares every queued triangle once, then clears and draws all tiles, both in parallel, and returns once the image is finished.
void TileRenderer::EndFrame()
{
    const int triangleCount = static_cast<int>(m_triangles.size());
    m_prepared.resize(triangleCount);

    const int chunkCount = (triangleCount + PREPARE_CHUNK - 1) / PREPARE_CHUNK;
    m_pool.ParallelFor(chunkCount, [this](int chunk, int) { PrepareChunk(chunk); });

    m_pool.ParallelFor(m_grid.GetTileCount(), [this](int tile, int thread) { RenderTile(tile, thread); });
}

// Returns how many screen triangles were sent to the rasterizer for the current frame.
int TileRenderer::GetRasterizedTriangleCount() const
{
    return static_cast<int>(m_triangles.size());
}

// Returns the counters of each render thread for the last drawn frame.
const std::vector<ThreadStats>& TileRenderer::GetThreadStats() const
{
    return m_threadStats;
}

// Prepares one block of queued triangles.
void TileRenderer::PrepareChunk(int chunk)
{
    const int first = chunk * PREPARE_CHUNK;
    const int last = std::min(first + PREPARE_CHUNK, static_cast<int>(m_triangles.size()));

    for (int i = first; i < last; ++i)
    {
        const QueuedTriangle& triangle = m_triangles[i];
        m_prepared[i] = Renderer::Prepare(triangle.vertices[0], triangle.vertices[1], triangle.vertices[2]);
    }
}

// Clears one tile, draws its triangles in submission order limited to its pixels, and counts the work in the thread's stats.
void TileRenderer::RenderTile(int tile, int thread)
{
    const auto start = std::chrono::steady_clock::now();
    ThreadStats& stats = m_threadStats[thread];

    const PixelRect bounds = m_grid.GetTileRect(tile);
    m_target.ClearRect(bounds, m_clearColor);

    std::vector<uint32_t>& bin = m_bins[tile];
    const auto transparentBegin = std::stable_partition(bin.begin(), bin.end(), [this](uint32_t index)
    {
        return m_triangles[index].shader->GetOpacity() >= 1.0f;
    });

    std::stable_sort(transparentBegin, bin.end(), [this](uint32_t a, uint32_t b)
    {
        const glm::vec3& da = m_prepared[a].depths;
        const glm::vec3& db = m_prepared[b].depths;

        return da.x + da.y + da.z > db.x + db.y + db.z;
    });

    for (const uint32_t index : m_bins[tile])
    {
        const Renderer::DrawStats drawn = m_renderer.Draw(m_prepared[index], *m_triangles[index].shader, bounds);

        if (drawn.coveredPixels > 0)
            ++stats.tileTriangles;

        stats.coveredPixels += drawn.coveredPixels;
        stats.shadedPixels += drawn.shadedPixels;
    }

    ++stats.tiles;
    stats.busyMs += std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
}
