// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Physics/Pipe.hpp"
#include "Sound/SND.hpp"

namespace Pipe {

enum { SFX_BREAK_PIPE = 0x171 };

const u16 tornTiles[TORN_COUNT][3][2] = {
    {
        { TILE_TORN_TOP, TILE_TORN_TOP + 1 },
        { TILE_TORN_TOP + TILE_COLOR_1_OFFSET, TILE_TORN_TOP + TILE_COLOR_1_OFFSET + 1 },
        { TILE_TORN_TOP + TILE_COLOR_2_OFFSET, TILE_TORN_TOP + TILE_COLOR_2_OFFSET + 1 }
    },
    {
        { TILE_TORN_BOTTOM, TILE_TORN_BOTTOM + 1 },
        { TILE_TORN_BOTTOM + TILE_COLOR_1_OFFSET, TILE_TORN_BOTTOM + TILE_COLOR_1_OFFSET + 1 },
        { TILE_TORN_BOTTOM + TILE_COLOR_2_OFFSET, TILE_TORN_BOTTOM + TILE_COLOR_2_OFFSET + 1 }
    }
};

const u16 hitResults[PIECE_COUNT] = {
    HIT_BROKEN, HIT_BROKEN, HIT_BROKEN, HIT_BROKEN,
    HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED,
    HIT_PUSHED, HIT_PUSHED, HIT_PUSHED, HIT_PUSHED,
    HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED,
    HIT_PUSHED, HIT_PUSHED, HIT_PUSHED, HIT_PUSHED,

    HIT_BROKEN, HIT_BROKEN, HIT_BROKEN, HIT_BROKEN,
    HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED,
    HIT_PUSHED, HIT_PUSHED, HIT_PUSHED, HIT_PUSHED,
    HIT_MOVED, HIT_MOVED, HIT_MOVED, HIT_MOVED,
    HIT_PUSHED, HIT_PUSHED, HIT_PUSHED, HIT_PUSHED
};

static inline void setTornTiles(u16 x, u16 y, TornEnd end, u8 color)
{
    setTile(x, y, tornTiles[end][color][0]);
    setTile(x + TILE_WIDTH, y, tornTiles[end][color][1]);
}

bool canHit(TileType type)
{
    if (!isPipe(type) || (type & TILE_SOLID) == 0)
        return false;
    switch (getPart(type)) {
    default:
        return true;
    case PART_6:
    case PART_7:
    case PART_14:
    case PART_15:
    case PART_TORN_TOP_LEFT:
    case PART_TORN_TOP_RIGHT:
    case PART_TORN_BOTTOM_LEFT:
    case PART_22:
    case PART_TORN_BOTTOM_RIGHT:
    case PART_MINI_TORN_BOTTOM:
    case PART_MINI_TORN_TOP:
    case PART_31:
        return false;
    }
}

void restore(fx32 x, fx32 y, u8 length, s32 piece, s32 color)
{
    Restorer restorer;
    restorer.x = x >> 12;
    restorer.y = -y >> 12;
    restorer.length = length;
    restorer.piece = piece;
    restorer.color = color;

    if (piece >= BROKEN_TOP && piece <= PUSHED_WHOLE_UP) {
        if (!restorer.beginVertical() && !restorer.fillVertical())
            restorer.endVertical();
    } else if (piece <= PUSHED_WHOLE_RIGHT) {
        if (!restorer.beginHorizontal() && !restorer.fillHorizontal())
            restorer.endHorizontal();
    } else if (piece <= MINI_PUSHED_WHOLE_UP) {
        if (!restorer.beginVerticalMini() && !restorer.fillVerticalMini())
            restorer.endVerticalMini();
    } else {
        if (!restorer.beginHorizontalMini() && !restorer.fillHorizontalMini())
            restorer.endHorizontalMini();
    }
}

u16 Restorer::getColored(u16 tile) const
{
    if (color == COLOR_1)
        tile += TILE_COLOR_1_OFFSET;
    else if (color == COLOR_2)
        tile += TILE_COLOR_2_OFFSET;
    return tile;
}

s32 hit(TileType type, u16 x, u16 y, u8 direction, s8 playerID)
{
    if (!isPipe(type) || (type & TILE_SOLID) == 0 || type == (TILE_PIPE | PART_31) || (type & PIPE_FIXED) != 0)
        return HIT_NOTHING;

    Hit hit;                        // its piece stays unset when nothing below looks for one
    hit.tileType = type;
    hit.x = TILE_CORNER(x);
    hit.y = TILE_CORNER(y);
    hit.direction = direction;
    hit.playerID = playerID;

    u32 part = getPart(type);
    switch (part) {
    case PART_TOP_LEFT:
    case PART_TOP_RIGHT:
    case PART_BOTTOM_LEFT:
    case PART_BOTTOM_RIGHT:
    case PART_VERTICAL_LEFT:
    case PART_VERTICAL_RIGHT:
    case PART_20:
        hit.hitVertical();
        break;
    case PART_LEFT_TOP:
    case PART_LEFT_BOTTOM:
    case PART_RIGHT_TOP:
    case PART_RIGHT_BOTTOM:
    case PART_HORIZONTAL_TOP:
    case PART_HORIZONTAL_BOTTOM:
        if (direction < PUSH_DOWN) {
            if (part == PART_LEFT_TOP || part == PART_LEFT_BOTTOM)
                hit.direction = PUSH_RIGHT;
            if (part == PART_RIGHT_TOP || part == PART_RIGHT_BOTTOM)
                hit.direction = PUSH_LEFT;
            hit.hitHorizontal();
        }
        break;
    case PART_MINI_TOP:
    case PART_MINI_BOTTOM:
    case PART_MINI_VERTICAL:
        hit.hitVerticalMini();
        break;
    case PART_MINI_LEFT:
    case PART_MINI_RIGHT:
    case PART_MINI_HORIZONTAL:
        hit.hitHorizontalMini();
        break;
    case PART_6:
    case PART_7:
    case PART_14:
    case PART_15:
    case PART_TORN_TOP_LEFT:
    case PART_TORN_TOP_RIGHT:
    case PART_TORN_BOTTOM_LEFT:
    case PART_22:
    case PART_TORN_BOTTOM_RIGHT:
    case PART_MINI_TORN_BOTTOM:
    case PART_MINI_TORN_TOP:
    case PART_31:
        return HIT_NOTHING;
    }
    if (hit.piece >= PIECE_COUNT)   // those of another color than the first too
        return HIT_NOTHING;
    return hitResults[hit.piece & 0x1F];
}

// Whether a vertical pipe goes on in this tile, from below and from above.
static inline bool goesUp(u32 type)
{
    u32 part = getPart(type);
    return isPipe(type) && (part == PART_VERTICAL_LEFT || part == PART_TORN_BOTTOM_LEFT || part == PART_TORN_TOP_LEFT
                            || part == PART_BOTTOM_LEFT || part == PART_TOP_LEFT);
}

static inline bool goesDown(u32 type)
{
    u32 part = getPart(type);
    return isPipe(type) && (part == PART_VERTICAL_LEFT || part == PART_TORN_BOTTOM_LEFT || part == PART_BOTTOM_LEFT);
}

static inline bool goesUpMini(u32 type)
{
    u32 part = getPart(type);
    return isPipe(type) && (part == PART_MINI_TOP || part == PART_MINI_BOTTOM || part == PART_MINI_TORN_BOTTOM
                            || part == PART_MINI_TORN_TOP || part == PART_MINI_VERTICAL);
}

static inline bool goesDownMini(u32 type)
{
    u32 part = getPart(type);
    return isPipe(type) && (part == PART_MINI_BOTTOM || part == PART_MINI_TORN_BOTTOM || part == PART_MINI_VERTICAL);
}

void Hit::hitHorizontalMini()
{
    if (direction == PUSH_DOWN || direction == PUSH_UP) {
        piece = PIECE_NONE;
        return;
    }

    u32 type = tileType;
    if (getPart(type) == PART_MINI_LEFT)
        direction = PUSH_RIGHT;
    if (getPart(type) == PART_MINI_RIGHT)
        direction = PUSH_LEFT;

    // Its left end.
    u16 left = x;
    u16 top = y;
    while (isPipe(type) && isHorizontalMini(type)) {
        left -= TILE_WIDTH;
        type = getTile(left, top);
    }
    left += TILE_WIDTH;

    // How much of it can be broken.
    type = getTile(left, top);
    u32 leftPart = getPart(type);
    u16 right = left;
    u16 length = 0;
    u16 first;
    do {
        if ((type & PIPE_FIXED) == 0) {
            if (length == 0)
                first = right;
            length++;
        }
        right += TILE_WIDTH;
        type = getTile(right, top);
    } while (isPipe(type) && isHorizontalMini(type));
    if (length == 0) {
        piece = PIECE_NONE;
        return;
    }

    if (leftPart == PART_MINI_LEFT && getPart(type) == PART_MINI_RIGHT) {   // this tile is already behind it: a mistake
        if (direction == PUSH_LEFT) {
            piece = MINI_PUSHED_WHOLE_LEFT;
            left = first;
        } else {
            piece = MINI_PUSHED_WHOLE_RIGHT;
        }
    } else {
        if (direction == PUSH_LEFT) {
            piece = MINI_PUSHED_RIGHT_END;
            left = first;
        } else {
            piece = MINI_PUSHED_LEFT_END;
        }
    }

    if (spawnPiece(left << 12, -(top << 12), piece, length, length, direction, playerID)) {
        for (; length != 0; length--) {
            setTile(left, top, 0);
            left += TILE_WIDTH;
        }
    }
}

void Hit::hitVerticalMini()
{
    u32 type = tileType;
    u16 left = x;
    u16 top = y;
    while (goesUpMini(type)) {
        top -= TILE_WIDTH;
        type = getTile(left, top);
    }
    top += TILE_WIDTH;

    type = getTile(left, top);
    u32 topType = type;
    u16 bottom = top;
    u16 length = 0;
    u16 first;
    do {
        if ((type & PIPE_FIXED) == 0) {
            if (length == 0)
                first = bottom;
            length++;
        }
        bottom += TILE_WIDTH;
        type = getTile(left, bottom);
    } while (goesDownMini(type));
    if (length == 0) {
        piece = PIECE_NONE;
        return;
    }

    u32 bottomType = getTile(left, bottom - TILE_WIDTH);
    if ((direction == PUSH_DOWN && (topType & PIPE_FIXED) == 0) || (direction == PUSH_UP && (bottomType & PIPE_FIXED) == 0)) {
        if (getPart(topType) == PART_MINI_TOP && getPart(bottomType) == PART_MINI_BOTTOM) {
            piece = direction == PUSH_DOWN ? MINI_PUSHED_WHOLE_DOWN : MINI_PUSHED_WHOLE_UP;
        } else {
            if (getPart(topType) == PART_MINI_TOP)
                piece = MINI_PUSHED_TOP;
            if (getPart(bottomType) == PART_MINI_BOTTOM) {
                top = first;
                piece = MINI_PUSHED_BOTTOM;
            }
        }
    } else {
        u32 firstPart = getPart(getTile(left, first));
        u32 lastPart = getPart(getTile(left, first + length * TILE_WIDTH - TILE_WIDTH));
        if (firstPart == PART_MINI_TOP && lastPart == PART_MINI_BOTTOM) {
            piece = MINI_BROKEN_WHOLE;
        } else if (firstPart == PART_MINI_TORN_TOP && lastPart == PART_MINI_TORN_BOTTOM) {
            piece = MINI_BROKEN_MIDDLE;
            u32 above = getTile(left, first - TILE_WIDTH);
            if (isPipe(above) && above == PART_MINI_VERTICAL)               // never both
                setTile(left, first - TILE_WIDTH, TILE_MINI_TORN_TOP);
            u16 end = first + length * TILE_WIDTH;
            u32 below = getTile(left, end);
            if (isPipe(below) && getPart(below) == PART_MINI_VERTICAL)
                setTile(left, end, TILE_MINI_TORN_BOTTOM);
        } else {
            if (lastPart == PART_MINI_BOTTOM) {
                top = first;
                piece = MINI_BROKEN_BOTTOM;
                firstPart = getTile(left, first - TILE_WIDTH);              // the whole type from here on
                if (isPipe(firstPart) && getPart(firstPart) == PART_MINI_VERTICAL)
                    setTile(left, first - TILE_WIDTH, TILE_MINI_TORN_BOTTOM);
            }
            if (firstPart == PART_MINI_TOP) {
                top = first;
                piece = MINI_BROKEN_TOP;
                u16 end = first + length * TILE_WIDTH;
                u32 below = getTile(left, end);
                if (isPipe(below) && getPart(below) == PART_MINI_VERTICAL)
                    setTile(left, end, TILE_MINI_TORN_TOP);
            }
        }
        playBreakSound();
        Game::addMegaDestructionScore(playerID, 100);
    }

    if (spawnPiece(left << 12, -(top << 12), piece, length, length, direction, playerID)) {
        for (; length != 0; length--) {
            setTile(left, top, 0);
            top += TILE_WIDTH;
        }
    }
}

void Hit::hitHorizontal()
{
    if (direction == PUSH_DOWN || direction == PUSH_UP) {
        piece = PIECE_NONE;
        return;
    }

    u32 type = tileType;
    u16 left = x;
    u16 top = y;
    u8 color = (type & PIPE_COLOR_MASK) >> PIPE_COLOR_SHIFT;
    switch (getPart(type)) {
    case PART_LEFT_BOTTOM:
    case PART_RIGHT_BOTTOM:
    case PART_HORIZONTAL_BOTTOM:
    case PART_15:
        top -= TILE_WIDTH;
        type = getTile(left, top);
        break;
    }

    while (isPipe(type) && isHorizontal(type)) {
        left -= TILE_WIDTH;
        type = getTile(left, top);
    }
    left += TILE_WIDTH;

    type = getTile(left, top);
    u32 leftPart = getPart(type);
    u16 right = left;
    u16 length = 0;
    u16 first;
    do {
        if ((type & PIPE_FIXED) == 0) {
            if (length == 0)
                first = right;
            length++;
        }
        right += TILE_WIDTH;
        type = getTile(right, top);
    } while (isPipe(type) && isHorizontal(type));
    if (length == 0) {
        piece = PIECE_NONE;
        return;
    }

    u32 rightPart = getPart(getTile(right - TILE_WIDTH, top));
    if (leftPart == PART_LEFT_TOP && rightPart == PART_RIGHT_TOP) {
        if (direction == PUSH_LEFT) {
            piece = PUSHED_WHOLE_LEFT;
            left = first;
        } else {
            piece = PUSHED_WHOLE_RIGHT;
        }
    } else {
        if (direction == PUSH_LEFT) {
            piece = PUSHED_RIGHT_END;
            left = first;
        } else {
            piece = PUSHED_LEFT_END;
        }
    }
    piece |= color << PIPE_COLOR_SHIFT;

    if (spawnPiece(left << 12, -(top << 12), piece, length, length, direction, playerID)) {
        for (; length != 0; length--) {
            setTile(left, top, 0);
            setTile(left, top + TILE_WIDTH, 0);
            left += TILE_WIDTH;
        }
    }
}

void Hit::hitVertical()
{
    u32 type = tileType;
    u16 left = x;
    u16 top = y;
    u8 color = (type & PIPE_COLOR_MASK) >> PIPE_COLOR_SHIFT;
    switch (getPart(type)) {
    case PART_TOP_RIGHT:
    case PART_BOTTOM_RIGHT:
    case PART_VERTICAL_RIGHT:
    case PART_TORN_TOP_RIGHT:
    case PART_TORN_BOTTOM_RIGHT:
        left -= TILE_WIDTH;
        type = getTile(left, top);
        break;
    }

    while (goesUp(type)) {
        top -= TILE_WIDTH;
        type = getTile(left, top);
    }
    top += TILE_WIDTH;

    type = getTile(left, top);
    u32 topType = type;
    u16 bottom = top;
    u16 length = 0;
    u16 first;
    do {
        if ((type & PIPE_FIXED) == 0) {
            if (length == 0)
                first = bottom;
            length++;
        }
        bottom += TILE_WIDTH;
        type = getTile(left, bottom);
    } while (goesDown(type));
    if (length == 0) {
        piece = PIECE_NONE;
        return;
    }

    u32 bottomType = getTile(left, bottom - TILE_WIDTH);
    if ((direction == PUSH_DOWN && (topType & PIPE_FIXED) == 0) || (direction == PUSH_UP && (bottomType & PIPE_FIXED) == 0)) {
        if (getPart(topType) == PART_TOP_LEFT && getPart(bottomType) == PART_BOTTOM_LEFT) {
            piece = direction == PUSH_DOWN ? PUSHED_WHOLE_DOWN : PUSHED_WHOLE_UP;
        } else {
            if (getPart(topType) == PART_TOP_LEFT)
                piece = PUSHED_TOP;
            if (getPart(bottomType) == PART_BOTTOM_LEFT) {
                top = first;
                piece = PUSHED_BOTTOM;
            }
        }
    } else {
        u32 firstPart = getPart(getTile(left, first));
        u32 lastPart = getPart(getTile(left, first + length * TILE_WIDTH - TILE_WIDTH));
        if (firstPart == PART_TOP_LEFT && lastPart == PART_BOTTOM_LEFT) {
            piece = BROKEN_WHOLE;
        } else if (firstPart == PART_TORN_TOP_RIGHT && lastPart == PART_TORN_BOTTOM_RIGHT) {    // never: these are left halves
            piece = BROKEN_MIDDLE;
            u32 above = getTile(left, first - TILE_WIDTH);
            if (isPipe(above) && above == PART_VERTICAL_LEFT)               // never both either
                setTornTiles(left, first - TILE_WIDTH, TORN_AT_BOTTOM, color);
            u16 end = first + length * TILE_WIDTH;
            u32 below = getTile(left, end);
            if (isPipe(below) && getPart(below) == PART_VERTICAL_LEFT)
                setTornTiles(left, end, TORN_AT_TOP, color);
        } else if (lastPart == PART_BOTTOM_LEFT) {
            top = first;
            piece = BROKEN_BOTTOM;
            u32 above = getTile(left, first - TILE_WIDTH);
            if (isPipe(above) && getPart(above) == PART_VERTICAL_LEFT)
                setTornTiles(left, first - TILE_WIDTH, TORN_AT_BOTTOM, color);
        } else if (firstPart == PART_TOP_LEFT) {
            top = first;
            piece = BROKEN_TOP;
            u16 end = first + length * TILE_WIDTH;
            u32 below = getTile(left, end);
            if (isPipe(below) && getPart(below) == PART_VERTICAL_LEFT)
                setTornTiles(left, end, TORN_AT_TOP, color);
        }
        playBreakSound();
        Game::addMegaDestructionScore(playerID, 100);
    }
    piece |= color << PIPE_COLOR_SHIFT;

    if (spawnPiece(left << 12, -(top << 12), piece, length, length, direction, playerID)) {
        for (; length != 0; length--) {
            setTile(left, top, 0);
            setTile(left + TILE_WIDTH, top, 0);
            top += TILE_WIDTH;
        }
    }
}

void Hit::playBreakSound() const
{
    Vec3 position(x << 12, -(y << 12), 0);
    SND::playSFX(SFX_BREAK_PIPE, &position);
}

}
