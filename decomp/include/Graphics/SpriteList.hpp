#pragma once
// How the pictures made of hardware sprites are written: each is a list of sprites, the last one marked.

#include "Nitro/Gx.hpp"

#define SPRITE_8X8 0x00000000u
#define SPRITE_16X16 0x40000000u
#define SPRITE_32X32 0x80000000u
#define SPRITE_64X64 0xC0000000u
#define SPRITE_16X8 0x00004000u
#define SPRITE_32X8 0x40004000u
#define SPRITE_32X16 0x80004000u
#define SPRITE_64X32 0xC0004000u
#define SPRITE_8X16 0x00008000u
#define SPRITE_8X32 0x40008000u
#define SPRITE_16X32 0x80008000u
#define SPRITE_32X64 0xC0008000u

// Added to the size.
#define SPRITE_FLIP_H 0x10000000u
#define SPRITE_FLIP_V 0x20000000u
#define SPRITE_ROTATED 0x100u               // or scaled, by matrix 0
#define SPRITE_ROTATED_DOUBLE 0x300u        // with twice the room
#define SPRITE_XLU 0x400u                   // see-through
#define SPRITE_WINDOW 0x800u
#define SPRITE_MOSAIC 0x1000u
#define SPRITE_256_COLORS 0x2000u

// Added to the tile.
#define SPRITE_PRIORITY(n) ((n) << 10)

// x and y are the upper left corner's, from the picture's position.
#define SPRITE(x, y, size, tile, palette) { { (size) | ((x) & 0x1FF) << 16 | ((y) & 0xFF) }, { (tile) | (palette) << 12 } }
#define LAST_SPRITE(x, y, size, tile, palette) { { (size) | ((x) & 0x1FF) << 16 | ((y) & 0xFF) }, { 0xFFFF0000 | (tile) | (palette) << 12 } }
