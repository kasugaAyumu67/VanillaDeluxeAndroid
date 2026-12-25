#pragma once

#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Physics/CollisionMgr.hpp"

// The pipes that Mega Mario breaks off or pushes away. The piece that comes loose becomes an object of its own; when it
// is only pushed, its tiles come back once it has stopped. Places are in pixels, y downward, of a tile's corner; big
// pipes are two tiles wide and go by the left or the upper one.
namespace Pipe {

enum Direction {                    // where it is pushed
    PUSH_RIGHT,
    PUSH_LEFT,
    PUSH_DOWN,
    PUSH_UP
};

// Which piece came loose, by its ends: the mouth of the pipe, torn off, or cut because there is more of the pipe left.
// The ones of Mini Mario's pipes follow in the same order.
enum Piece {
    BROKEN_TOP,                     // these fly away
    BROKEN_BOTTOM,
    BROKEN_MIDDLE,
    BROKEN_WHOLE,
    VERTICAL_MOUTH_CUT,             // from the top
    VERTICAL_CUT_MOUTH,
    VERTICAL_MOUTH_MOUTH,
    VERTICAL_TORN_CUT,
    VERTICAL_CUT_TORN,
    VERTICAL_TORN_TORN,
    VERTICAL_MOUTH_TORN,
    VERTICAL_TORN_MOUTH,
    VERTICAL_CUT_CUT,
    PUSHED_TOP,
    PUSHED_BOTTOM,
    PUSHED_WHOLE_DOWN,
    PUSHED_WHOLE_UP,
    HORIZONTAL_CUT_MOUTH,           // from the left
    HORIZONTAL_MOUTH_CUT,
    HORIZONTAL_MOUTH_MOUTH,
    HORIZONTAL_CUT_CUT,
    PUSHED_RIGHT_END,
    PUSHED_LEFT_END,
    PUSHED_WHOLE_LEFT,
    PUSHED_WHOLE_RIGHT,

    MINI_BROKEN_TOP,
    MINI_BROKEN_BOTTOM,
    MINI_BROKEN_MIDDLE,
    MINI_BROKEN_WHOLE,
    MINI_VERTICAL_MOUTH_CUT,
    MINI_PUSHED_TOP = MINI_BROKEN_TOP + PUSHED_TOP,
    MINI_PUSHED_BOTTOM,
    MINI_PUSHED_WHOLE_DOWN,
    MINI_PUSHED_WHOLE_UP,
    MINI_HORIZONTAL_CUT_MOUTH,
    MINI_PUSHED_RIGHT_END = MINI_BROKEN_TOP + PUSHED_RIGHT_END,
    MINI_PUSHED_LEFT_END,
    MINI_PUSHED_WHOLE_LEFT,
    MINI_PUSHED_WHOLE_RIGHT,
    PIECE_COUNT,
    PIECE_NONE = PIECE_COUNT        // it doesn't move
};

// What hit() returns.
enum HitResult {
    HIT_NOTHING = -1,
    HIT_BROKEN,                     // it broke off
    HIT_MOVED,
    HIT_PUSHED
};

// The part of a pipe that a tile is: the lowest bits of its type.
enum Part {
    PART_TOP_LEFT,
    PART_TOP_RIGHT,
    PART_BOTTOM_LEFT,
    PART_BOTTOM_RIGHT,
    PART_VERTICAL_LEFT,
    PART_VERTICAL_RIGHT,
    PART_6,
    PART_7,
    PART_LEFT_TOP,
    PART_LEFT_BOTTOM,
    PART_RIGHT_TOP,
    PART_RIGHT_BOTTOM,
    PART_HORIZONTAL_TOP,
    PART_HORIZONTAL_BOTTOM,
    PART_14,
    PART_15,
    PART_MINI_TOP,
    PART_TORN_TOP_LEFT,
    PART_MINI_BOTTOM,
    PART_TORN_TOP_RIGHT,
    PART_20,
    PART_TORN_BOTTOM_LEFT,
    PART_22,
    PART_TORN_BOTTOM_RIGHT,
    PART_MINI_LEFT,
    PART_MINI_TORN_BOTTOM,
    PART_MINI_RIGHT,
    PART_MINI_TORN_TOP,
    PART_MINI_VERTICAL,
    PART_MINI_HORIZONTAL,
    PART_30,
    PART_31,
    PART_MASK = 0x1F,

    PIPE_FIXED = 0x20,              // it can't be broken
    PIPE_COLOR_SHIFT = 6,
    PIPE_COLOR_MASK = 0xC0
};

enum Color { COLOR_0, COLOR_1, COLOR_2 };

enum { TILE_WIDTH = 16 };           // in pixels

inline u32 getTile(u16 x, u16 y) { return CollisionMgr::getTileTypeAbs(x, y); }
inline void setTile(u16 x, u16 y, u16 tile) { Stage::stageLayout->changeTile(x, y, tile); }

inline bool isPipe(u32 type) { return (type & TILE_ENTRANCE) != 0; }
inline u32 getPart(u32 type) { return type & PART_MASK; }

// The upper half of a horizontal pipe.
inline bool isHorizontal(u32 type)
{
    u32 part = getPart(type);
    return part == PART_LEFT_TOP || part == PART_RIGHT_TOP || part == PART_HORIZONTAL_TOP;
}

inline bool isHorizontalMini(u32 type)
{
    u32 part = getPart(type);
    return part == PART_MINI_LEFT || part == PART_MINI_RIGHT || part == PART_MINI_HORIZONTAL;
}

bool canHit(TileType type);
s32 hit(TileType type, u16 x, u16 y, u8 direction, s8 playerID);        // HitResult

// Puts the tiles of a piece back where the object stopped; length in tiles.
void restore(fx32 x, fx32 y, u8 length, s32 piece, s32 color);

// The object for a piece. pushLength: how many of its tiles are pushed away.
bool spawnPiece(fx32 x, fx32 y, u16 piece, u8 length, u8 pushLength, u8 direction, s8 playerID);

// The numbers StageLayout::changeTile() knows a pipe's tiles by: a big pipe's right or lower half is the next one, and the
// other colors follow at fixed distances.
enum {
    TILE_FIXED_TOP = 0x15,
    TILE_FIXED_BOTTOM = 0x17,
    TILE_FIXED_LEFT = 0x19,
    TILE_FIXED_RIGHT = 0x1B,
    TILE_TORN_TOP = 0x1D,
    TILE_FIXED_VERTICAL = 0x1F,
    TILE_FIXED_HORIZONTAL = 0x21,
    TILE_TORN_BOTTOM = 0x23,
    TILE_VERTICAL = 0x25,
    TILE_BOTTOM = 0x27,
    TILE_TOP = 0x29,
    TILE_LEFT = 0x2B,
    TILE_HORIZONTAL = 0x2D,
    TILE_RIGHT = 0x2F,

    TILE_MINI_FIXED_TOP = 0x71,
    TILE_MINI_FIXED_BOTTOM,
    TILE_MINI_FIXED_LEFT,
    TILE_MINI_FIXED_RIGHT,
    TILE_MINI_FIXED_VERTICAL,
    TILE_MINI_FIXED_HORIZONTAL,
    TILE_MINI_TORN_BOTTOM,
    TILE_MINI_TORN_TOP,
    TILE_MINI_VERTICAL,
    TILE_MINI_HORIZONTAL,
    TILE_MINI_TOP,
    TILE_MINI_BOTTOM,
    TILE_MINI_LEFT,
    TILE_MINI_RIGHT,

    TILE_COLOR_1_OFFSET = 0x24,
    TILE_COLOR_2_OFFSET = 0x40
};

struct TilePair {                   // the same part of a pipe
    u16 fixed;
    u16 breakable;

    u16 get(u32 type) const { return (type & PIPE_FIXED) != 0 ? fixed : breakable; }     // like the tile that is there
};

// Puts a piece's tiles back, from its first tile to its last. Where something else is by now, it ends.
struct Restorer {
    u16 x;                          // the next tile
    u16 y;
    s16 length;                     // how many are left
    s32 piece;                      // Piece
    s32 color;                      // Color

    // The first tile of a piece, all but the last, the last. true: there is nothing more to do.
    bool beginVertical();
    bool fillVertical();
    void endVertical();
    bool beginHorizontal();
    bool fillHorizontal();
    void endHorizontal();
    bool beginVerticalMini();
    bool fillVerticalMini();
    void endVerticalMini();
    bool beginHorizontalMini();
    bool fillHorizontalMini();
    void endHorizontalMini();

    u16 getColored(u16 tile) const;
};
CHECK_SIZEOF(Restorer, 0x10);

// One hit on a pipe.
struct Hit {
    s32 piece;                      // Piece, and the color of a big one from bit 6; the outcome
    u32 tileType;
    u16 x;
    u16 y;
    u8 direction;                   // Direction
    s8 playerID;

    void hitVertical();
    void hitHorizontal();
    void hitVerticalMini();
    void hitHorizontalMini();
    void playBreakSound() const;
};
CHECK_SIZEOF(Hit, 0x10);

enum TornEnd { TORN_AT_TOP, TORN_AT_BOTTOM, TORN_COUNT };

extern const TilePair horizontalBeginTiles[4];          // from PUSHED_RIGHT_END
extern const TilePair verticalBeginTiles[4];            // from PUSHED_TOP
extern const TilePair horizontalMiniBeginTiles[4];
extern const TilePair verticalMiniBeginTiles[4];
extern const u16 tornTiles[TORN_COUNT][3][2];           // by TornEnd, color, left and right half
extern const TilePair horizontalEndTiles[8];            // from HORIZONTAL_CUT_MOUTH
extern const TilePair horizontalMiniEndTiles[8];
extern const TilePair verticalEndTiles[13];             // from VERTICAL_MOUTH_CUT
extern const TilePair verticalMiniEndTiles[13];
extern const u16 hitResults[PIECE_COUNT];               // HitResult

}
