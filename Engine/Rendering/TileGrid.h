#pragma once

#include "PixelRect.h"

class TileGrid
{
public:
    static constexpr int TILE_SIZE = 32;

    // Splits an image into square tiles, the last column and row cropped to its edges.
    TileGrid(int width, int height);

    // Returns the number of tiles per row.
    int GetColumns() const;

    // Returns the total number of tiles.
    int GetTileCount() const;

    // Returns the pixels covered by a tile.
    PixelRect GetTileRect(int tile) const;

    // Returns the columns and rows of the tiles touched by a pixel rectangle, false if it misses the image.
    bool GetTileRange(const PixelRect& pixels, PixelRect& tiles) const;

private:
    int m_width;
    int m_height;
    int m_columns;
    int m_rows;
};
