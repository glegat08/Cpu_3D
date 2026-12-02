#include "TileGrid.h"

#include <algorithm>

// Splits an image into square tiles, the last column and row cropped to its edges.
TileGrid::TileGrid(int width, int height)
    : m_width(width)
    , m_height(height)
    , m_columns((width + TILE_SIZE - 1) / TILE_SIZE)
    , m_rows((height + TILE_SIZE - 1) / TILE_SIZE)
{
}

// Returns the number of tiles per row.
int TileGrid::GetColumns() const
{
    return m_columns;
}

// Returns the total number of tiles.
int TileGrid::GetTileCount() const
{
    return m_columns * m_rows;
}

// Returns the pixels covered by a tile.
PixelRect TileGrid::GetTileRect(int tile) const
{
    const int minX = (tile % m_columns) * TILE_SIZE;
    const int minY = (tile / m_columns) * TILE_SIZE;
    return { minX, minY, std::min(minX + TILE_SIZE, m_width) - 1, std::min(minY + TILE_SIZE, m_height) - 1 };
}

// Returns the columns and rows of the tiles touched by a pixel rectangle, false if it misses the image.
bool TileGrid::GetTileRange(const PixelRect& pixels, PixelRect& tiles) const
{
    const int minX = std::max(pixels.minX, 0);
    const int minY = std::max(pixels.minY, 0);
    const int maxX = std::min(pixels.maxX, m_width - 1);
    const int maxY = std::min(pixels.maxY, m_height - 1);

    if (minX > maxX || minY > maxY)
        return false;

    tiles = { minX / TILE_SIZE, minY / TILE_SIZE, maxX / TILE_SIZE, maxY / TILE_SIZE };
    return true;
}
