// ov000
#include "Game/StageLayout.hpp"

// Where the common tiles are, and room to unpack palettes before the tiles are there.
void* const StageLayout::bgVram = (void*)0x06000000;

const u32 StageLayout::scrollChunkFileIDs[SCROLL_CHUNK_COMMON_COUNT] = {
    0xC5170057,     // SCROLL_CHUNK_FREE
    0xC5140054,     // SCROLL_CHUNK_CLOSED
    0xC5160056,     // SCROLL_CHUNK_LEFT_UP
    0xC5150055,     // SCROLL_CHUNK_LEFT_DOWN
    0xC5190059,     // SCROLL_CHUNK_RIGHT_UP
    0xC5180058      // SCROLL_CHUNK_RIGHT_DOWN
};

const u16 StageLayout::bossBackgrounds[] = {
    0x01, 0x2D, 0x27, 0x29, 0x2D, 0x2F, 0x31, 0x37, 0x3A, 0x3D, 0x3E, 0x3F, 0x41, TILESET_COUNT
};

const u16 StageLayout::scrollTileColumns[16] = {
    0x8000, 0x4000, 0x2000, 0x1000, 0x800, 0x400, 0x200, 0x100, 0x80, 0x40, 0x20, 0x10, 8, 4, 2, 1
};

const VecFx32Pair StageLayout::shakeDirections[8] = {
    { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 }
};

// A line of 16 pixels each.
#define FULL 0xFFFF
#define UPPER_ROWS(count, row) ((row) < (count) ? FULL : 0)
#define LOWER_ROWS(first, row) ((row) >= (first) ? FULL : 0)
#define RIGHT_COLUMNS(first, row) (FULL >> (first))
#define LEFT_COLUMNS(count, row) ((count) == 0 ? FULL : FULL & ~(FULL >> (count)))
#define LOWER_RIGHT_HALF(unused, row) ((2 << (row)) - 1)
#define UPPER_RIGHT_HALF(unused, row) (FULL >> (row))
#define LOWER_LEFT_HALF(unused, row) (FULL & ~(FULL >> ((row) + 1)))
#define UPPER_LEFT_HALF(unused, row) (FULL & FULL << (row))

#define SHAPE(line, n) { line(n, 0), line(n, 1), line(n, 2), line(n, 3), line(n, 4), line(n, 5), line(n, 6), line(n, 7), \
    line(n, 8), line(n, 9), line(n, 10), line(n, 11), line(n, 12), line(n, 13), line(n, 14), line(n, 15) }
#define SHAPES(line) SHAPE(line, 0), SHAPE(line, 1), SHAPE(line, 2), SHAPE(line, 3), SHAPE(line, 4), SHAPE(line, 5), \
    SHAPE(line, 6), SHAPE(line, 7), SHAPE(line, 8), SHAPE(line, 9), SHAPE(line, 10), SHAPE(line, 11), SHAPE(line, 12), \
    SHAPE(line, 13), SHAPE(line, 14), SHAPE(line, 15)

const u16 StageLayout::scrollTileShapes[SCROLL_SHAPE_COUNT][16] = {
    SHAPES(UPPER_ROWS),             // SCROLL_SHAPE_UPPER_ROWS
    SHAPES(LOWER_ROWS),             // SCROLL_SHAPE_LOWER_ROWS
    SHAPES(RIGHT_COLUMNS),          // SCROLL_SHAPE_RIGHT_COLUMNS
    SHAPES(LEFT_COLUMNS),           // SCROLL_SHAPE_LEFT_COLUMNS
    SHAPE(LOWER_RIGHT_HALF, 0),     // SCROLL_SHAPE_DIAGONALS
    SHAPE(UPPER_RIGHT_HALF, 0),
    SHAPE(LOWER_LEFT_HALF, 0),
    SHAPE(UPPER_LEFT_HALF, 0)
};
