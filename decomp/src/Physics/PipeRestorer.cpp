// ov000
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Physics/Pipe.hpp"

namespace Pipe {

const TilePair horizontalBeginTiles[4] = {
    { TILE_FIXED_HORIZONTAL, TILE_HORIZONTAL },
    { TILE_FIXED_LEFT, TILE_LEFT },
    { TILE_FIXED_LEFT, TILE_LEFT },
    { TILE_FIXED_LEFT, TILE_LEFT }
};

const TilePair verticalBeginTiles[4] = {
    { TILE_FIXED_TOP, TILE_TOP },
    { TILE_FIXED_VERTICAL, TILE_VERTICAL },
    { TILE_FIXED_TOP, TILE_TOP },
    { TILE_FIXED_VERTICAL, TILE_VERTICAL }
};

const TilePair horizontalMiniBeginTiles[4] = {
    { TILE_MINI_FIXED_HORIZONTAL, TILE_MINI_HORIZONTAL },
    { TILE_MINI_FIXED_LEFT, TILE_MINI_LEFT },
    { TILE_MINI_FIXED_LEFT, TILE_MINI_LEFT },
    { TILE_MINI_FIXED_LEFT, TILE_MINI_LEFT }
};

const TilePair verticalMiniBeginTiles[4] = {
    { TILE_MINI_FIXED_TOP, TILE_MINI_TOP },
    { TILE_MINI_FIXED_BOTTOM, TILE_MINI_FIXED_VERTICAL },
    { TILE_MINI_FIXED_TOP, TILE_MINI_TOP },
    { TILE_MINI_FIXED_VERTICAL, TILE_MINI_VERTICAL }
};

const TilePair horizontalEndTiles[8] = {
    { TILE_FIXED_RIGHT, TILE_RIGHT },
    { TILE_FIXED_HORIZONTAL, TILE_HORIZONTAL },
    { TILE_FIXED_RIGHT, TILE_RIGHT },
    { TILE_FIXED_HORIZONTAL, TILE_HORIZONTAL },
    { TILE_FIXED_RIGHT, TILE_RIGHT },
    { TILE_FIXED_HORIZONTAL, TILE_HORIZONTAL },
    { TILE_FIXED_RIGHT, TILE_RIGHT },
    { TILE_FIXED_HORIZONTAL, TILE_HORIZONTAL }
};

const TilePair horizontalMiniEndTiles[8] = {
    { TILE_MINI_FIXED_RIGHT, TILE_MINI_RIGHT },
    { TILE_MINI_FIXED_HORIZONTAL, TILE_MINI_HORIZONTAL },
    { TILE_MINI_FIXED_RIGHT, TILE_MINI_RIGHT },
    { TILE_MINI_FIXED_HORIZONTAL, TILE_MINI_HORIZONTAL },
    { TILE_MINI_FIXED_RIGHT, TILE_MINI_RIGHT },
    { TILE_MINI_FIXED_HORIZONTAL, TILE_MINI_HORIZONTAL },
    { TILE_MINI_FIXED_RIGHT, TILE_MINI_RIGHT },
    { TILE_MINI_FIXED_HORIZONTAL, TILE_MINI_HORIZONTAL }
};

const TilePair verticalEndTiles[13] = {
    { TILE_FIXED_VERTICAL, TILE_VERTICAL },
    { TILE_FIXED_BOTTOM, TILE_BOTTOM },
    { TILE_FIXED_BOTTOM, TILE_BOTTOM },
    { TILE_FIXED_VERTICAL, TILE_VERTICAL },
    { TILE_TORN_BOTTOM, TILE_TORN_BOTTOM },
    { TILE_TORN_BOTTOM, TILE_TORN_BOTTOM },
    { TILE_TORN_BOTTOM, TILE_TORN_BOTTOM },
    { TILE_TORN_BOTTOM, TILE_TORN_BOTTOM },
    { TILE_FIXED_VERTICAL, TILE_VERTICAL },
    { TILE_FIXED_VERTICAL, TILE_VERTICAL },
    { TILE_FIXED_BOTTOM, TILE_BOTTOM },
    { TILE_FIXED_BOTTOM, TILE_BOTTOM },
    { TILE_FIXED_BOTTOM, TILE_BOTTOM }
};

const TilePair verticalMiniEndTiles[13] = {
    { TILE_MINI_FIXED_VERTICAL, TILE_MINI_VERTICAL },
    { TILE_MINI_FIXED_BOTTOM, TILE_MINI_BOTTOM },
    { TILE_MINI_FIXED_BOTTOM, TILE_MINI_BOTTOM },
    { TILE_MINI_FIXED_VERTICAL, TILE_MINI_VERTICAL },
    { TILE_MINI_TORN_BOTTOM, TILE_MINI_TORN_BOTTOM },
    { TILE_MINI_TORN_BOTTOM, TILE_MINI_TORN_BOTTOM },
    { TILE_MINI_TORN_BOTTOM, TILE_MINI_TORN_BOTTOM },
    { TILE_MINI_TORN_BOTTOM, TILE_MINI_TORN_BOTTOM },
    { TILE_MINI_FIXED_VERTICAL, TILE_MINI_VERTICAL },
    { TILE_MINI_FIXED_VERTICAL, TILE_MINI_VERTICAL },
    { TILE_MINI_FIXED_BOTTOM, TILE_MINI_BOTTOM },
    { TILE_MINI_FIXED_BOTTOM, TILE_MINI_BOTTOM },
    { TILE_MINI_FIXED_BOTTOM, TILE_MINI_BOTTOM }
};

// The two halves of a big pipe.
static inline void setVerticalTiles(u16 x, u16 y, u16 tile)
{
    setTile(x, y, tile);
    setTile(x + TILE_WIDTH, y, tile + 1);
}

static inline void setHorizontalTiles(u16 x, u16 y, u16 tile)
{
    setTile(x, y, tile);
    setTile(x, y + TILE_WIDTH, tile + 1);
}

// The upper or left half of a tile of a pipe that isn't torn.
static inline bool isVertical(u32 type)
{
    u32 part = getPart(type);
    return part == PART_TOP_LEFT || part == PART_BOTTOM_LEFT || part == PART_VERTICAL_LEFT;
}

// With the left mouth of a horizontal one instead of the lower mouth: a mistake.
static inline bool isVerticalMini(u32 type)
{
    u32 part = getPart(type);
    return part == PART_MINI_TOP || part == PART_MINI_LEFT || part == PART_MINI_VERTICAL;
}

void Restorer::endHorizontalMini()
{
    const TilePair& tiles = horizontalMiniEndTiles[(u16)(piece - MINI_HORIZONTAL_CUT_MOUTH)];
    u32 type = getTile(x, y);
    if (type == TILE_EMPTY || (isPipe(type) && isHorizontal(type)))     // not isHorizontalMini(): a mistake
        setTile(x, y, tiles.get(type));
}

bool Restorer::fillHorizontalMini()
{
    u32 type = getTile(x, y);
    if (type != TILE_EMPTY && !(isPipe(type) && isHorizontalMini(type)))
        return true;
    if (length == 0 && (piece == MINI_PUSHED_RIGHT_END || piece == MINI_PUSHED_WHOLE_LEFT)) {
        setTile(x, y, TILE_MINI_RIGHT);
        return true;
    }
    while (length > 1) {
        setTile(x, y, TILE_MINI_HORIZONTAL);
        x += TILE_WIDTH;
        length--;
    }
    return false;
}

bool Restorer::beginHorizontalMini()
{
    u16 left = x;
    u16 top = y;
    const TilePair& tiles = horizontalMiniBeginTiles[(u16)(piece - MINI_PUSHED_RIGHT_END)];
    u32 type = getTile(left, top);
    if (type != TILE_EMPTY) {
        if (!isPipe(type)) {
            if ((piece != MINI_PUSHED_RIGHT_END && piece != MINI_PUSHED_WHOLE_LEFT) || length == 0)
                return true;
            x += TILE_WIDTH;
            return false;
        }
        if (!isHorizontalMini(type)) {
            if (length == 0)
                return true;
            x += TILE_WIDTH;
            left = x;
            getTile(left, top);
            setTile(left, top, getColored(length == 1 ? TILE_MINI_RIGHT : TILE_MINI_HORIZONTAL));
            x += TILE_WIDTH;
            length--;
            return length <= 0;
        }
    }

    u16 tile;
    if (length != 0)
        tile = tiles.get(type);
    else if (piece == MINI_PUSHED_LEFT_END || piece == MINI_PUSHED_WHOLE_RIGHT)
        tile = (type & PIPE_FIXED) != 0 ? TILE_MINI_FIXED_LEFT : TILE_MINI_LEFT;
    else
        tile = (type & PIPE_FIXED) != 0 ? TILE_MINI_FIXED_RIGHT : TILE_MINI_RIGHT;
    setTile(left, top, tile);
    x += TILE_WIDTH;
    length--;
    return length < 0;
}

void Restorer::endVerticalMini()
{
    const TilePair& tiles = verticalMiniEndTiles[(u16)(piece - MINI_VERTICAL_MOUTH_CUT)];
    u32 type = getTile(x, y);
    if (type == TILE_EMPTY || (isPipe(type) && isVerticalMini(type)))
        setTile(x, y, tiles.get(type));
}

bool Restorer::fillVerticalMini()
{
    while (length > 1) {
        u32 type = getTile(x, y);
        setTile(x, y, (type & PIPE_FIXED) != 0 ? TILE_MINI_FIXED_VERTICAL : TILE_MINI_VERTICAL);
        y += TILE_WIDTH;
        length--;
    }
    return false;
}

bool Restorer::beginVerticalMini()
{
    u16 left = x;
    u16 top = y;
    const TilePair& tiles = verticalMiniBeginTiles[(u16)(piece - MINI_PUSHED_TOP)];
    u32 type = getTile(left, top);
    if (type != TILE_EMPTY) {
        if (!isPipe(type))
            return true;
        if (!isVerticalMini(type)) {
            if (length == 0)
                return true;
            y += TILE_WIDTH;
            top = y;
            getTile(left, top);
            setTile(left, top, length == 1 ? TILE_MINI_BOTTOM : TILE_MINI_VERTICAL);
            y += TILE_WIDTH;
            length--;
            return length <= 0;
        }
    }

    u16 tile;
    if (length == 0 && (piece == MINI_PUSHED_BOTTOM || piece == MINI_PUSHED_WHOLE_UP))
        tile = (type & PIPE_FIXED) != 0 ? TILE_MINI_FIXED_BOTTOM : TILE_MINI_BOTTOM;
    else
        tile = tiles.get(type);
    setTile(left, top, tile);
    y += TILE_WIDTH;
    length--;
    return length <= 0;
}

void Restorer::endHorizontal()
{
    const TilePair& tiles = horizontalEndTiles[(u16)(piece - HORIZONTAL_CUT_MOUTH)];
    u32 type = getTile(x, y);
    if (type == TILE_EMPTY || (isPipe(type) && isHorizontal(type)))
        setHorizontalTiles(x, y, getColored(tiles.get(type)));
}

bool Restorer::fillHorizontal()
{
    u32 type = getTile(x, y);
    if (type != TILE_EMPTY && !(isPipe(type) && isHorizontal(type)))
        return true;
    if (length == 0) {
        u16 tile = getColored(TILE_RIGHT);
        if (piece == PUSHED_RIGHT_END || piece == PUSHED_WHOLE_LEFT) {
            setHorizontalTiles(x, y, tile);
            return true;
        }
    }
    u16 tile = getColored(TILE_HORIZONTAL);
    while (length > 1) {
        setHorizontalTiles(x, y, tile);
        x += TILE_WIDTH;
        length--;
    }
    return false;
}

bool Restorer::beginHorizontal()
{
    u16 left = x;
    u16 top = y;
    const TilePair& tiles = horizontalBeginTiles[(u16)(piece - PUSHED_RIGHT_END)];
    u32 type = getTile(left, top);
    if (type != TILE_EMPTY) {
        if (!isPipe(type)) {
            if ((piece != PUSHED_RIGHT_END && piece != PUSHED_WHOLE_LEFT) || length == 0)
                return true;
            x += TILE_WIDTH;
            return false;
        }
        if (!isHorizontal(type)) {
            if (length == 0)
                return true;
            x += TILE_WIDTH;
            left = x;
            getTile(left, top);
            setHorizontalTiles(left, top, getColored(length == 1 ? TILE_RIGHT : TILE_HORIZONTAL));
            x += TILE_WIDTH;
            length--;
            return length <= 0;
        }
    }

    u16 tile;
    if (length != 0)
        tile = tiles.get(type);
    else if (piece == PUSHED_LEFT_END || piece == PUSHED_WHOLE_RIGHT)
        tile = (type & PIPE_FIXED) != 0 ? TILE_FIXED_LEFT : TILE_LEFT;
    else
        tile = (type & PIPE_FIXED) != 0 ? TILE_FIXED_RIGHT : TILE_RIGHT;
    setHorizontalTiles(left, top, getColored(tile));
    x += TILE_WIDTH;
    length--;
    return length < 0;
}

void Restorer::endVertical()
{
    const TilePair& tiles = verticalEndTiles[(u16)(piece - VERTICAL_MOUTH_CUT)];
    u32 type = getTile(x, y);
    if (type == TILE_EMPTY || (isPipe(type) && isVertical(type)))
        setVerticalTiles(x, y, getColored(tiles.get(type)));
}

bool Restorer::fillVertical()
{
    while (length > 1) {
        u32 type = getTile(x, y);
        setVerticalTiles(x, y, getColored((type & PIPE_FIXED) != 0 ? TILE_FIXED_VERTICAL : TILE_VERTICAL));
        y += TILE_WIDTH;
        length--;
    }
    return false;
}

bool Restorer::beginVertical()
{
    u16 left = x;
    u16 top = y;
    if (piece == PUSHED_BOTTOM || piece == PUSHED_WHOLE_UP) {
        if (length >= 1)
            y += TILE_WIDTH;
        if (length == 1) {
            setVerticalTiles(left, top + TILE_WIDTH, getColored(TILE_BOTTOM));
            return true;
        }
    }

    top = y;
    const TilePair& tiles = verticalBeginTiles[(u16)(piece - PUSHED_TOP)];
    u32 type = getTile(left, top);
    if (type != TILE_EMPTY) {
        if (!isPipe(type)) {
            if ((piece != PUSHED_BOTTOM && piece != PUSHED_WHOLE_UP) || length == 0)
                return true;
            y += TILE_WIDTH;
            return false;
        }
        if (!isVertical(type)) {
            if (length == 0)
                return true;
            y += TILE_WIDTH;
            top = y;
            getTile(left, top);
            setVerticalTiles(left, top, getColored(length == 1 ? TILE_BOTTOM : TILE_VERTICAL));
            y += TILE_WIDTH;
            length--;
            return length <= 0;
        }
    }

    u16 tile;
    if (length == 0 && (piece == PUSHED_BOTTOM || piece == PUSHED_WHOLE_UP))
        tile = (type & PIPE_FIXED) != 0 ? TILE_FIXED_BOTTOM : TILE_BOTTOM;
    else
        tile = tiles.get(type);
    setVerticalTiles(left, top, getColored(tile));
    y += TILE_WIDTH;
    length--;
    return length <= 0;
}

}
