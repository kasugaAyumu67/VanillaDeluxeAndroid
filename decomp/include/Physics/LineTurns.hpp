#pragma once

#include "Physics/LineController.hpp"

#define HALF_TILE FX32(8)

inline void moveTo(LineController& line, fx32 x, fx32 y)
{
    line.position.x = x;
    line.position.y = y;
}

// One step along a curve; step is the angle for each pixel. False when the end of the line is there; it stays in its
// place then.
inline bool moveAlongCurve(LineController& line, fx32 radius, fx32 step)
{
    fx32 oldX = line.position.x;
    fx32 oldY = line.position.y;
    u16 oldAngle = line.curveAngle;
    line.curveAngle = oldAngle + FX_Mul(line.speed, step);
    line.velocity.x = FX_Mul(-FX_Sin(line.curveAngle), line.speed);
    line.velocity.y = FX_Mul(FX_Cos(line.curveAngle), line.speed);
    line.position.x = line.curveOrigin.x + FX_Mul(FX_Cos(line.curveAngle), radius);
    line.position.y = line.curveOrigin.y + FX_Mul(FX_Sin(line.curveAngle), radius);
    if (!line.checkEndTile())
        return true;
    moveTo(line, oldX, oldY);
    line.curveAngle = oldAngle;
    line.velocity.x = -line.velocity.x;
    line.velocity.y = -line.velocity.y;
    return false;
}

// How a LineController goes on where a line ends, which is at a corner of tiles. For the lines of each of the four tiles
// around it there is one function here: true when it went on. past says how far the angle of a curve is past its end
// already; it is negative when the line was followed backwards (to the left, down, clockwise).

// Lines that begin in this direction are left out: they would lead straight back.
enum LineExcept {
    EXCEPT_NONE,
    EXCEPT_HORIZONTAL,
    EXCEPT_VERTICAL
};

// The top of the tile a position is in. Tiles go by their top left, as getTileType counts a tile's top as part of it.
inline fx32 getLineTileY(fx32 y)
{
    return (y + TILE_SIZE) & -TILE_SIZE;
}

inline s32 getLineTile(const Vec2& tile)
{
    return CollisionMgr::getTileType(tile.x, tile.y);
}

// backwards: how this line leads away from the corner.
inline void turnToLine(LineController& line, fx32 x, fx32 y, s32 past, bool backwards)
{
    moveTo(line, x, y);
    if ((past < 0) != backwards)
        line.switchDirection();
}

// angle: the curve's at the corner.
inline void turnToCurve(LineController& line, fx32 x, fx32 y, s32 past, bool backwards, u16 angle)
{
    turnToLine(line, x, y, past, backwards);
    line.curveAngle = (past < 0) == backwards ? angle + past : angle - 1 - past;
}

// tile is the one up left of the corner. slopeX is where its slopes are entered, near the right side, and y the bottom.
inline bool turnUpLeft(LineController& line, s32 type, const Vec2& tile, fx32 slopeX, fx32 y, s32 past, LineExcept except)
{
    if (type == LINE_DESC_SLOPE) {
        turnToLine(line, slopeX, y, past, true);
        line.beginDescSlope();
    } else if (type == LINE_HORIZONTAL && except != EXCEPT_HORIZONTAL) {
        turnToLine(line, slopeX, y, past, true);
        line.beginHorizontal();
    } else if (type == LINE_VERTICAL && except != EXCEPT_VERTICAL) {
        turnToLine(line, tile.x + TILE_SIZE, y, past, false);
        line.beginVertical();
    } else if (type == LINE_DESC_FLAT_SLOPE_RIGHT) {
        turnToLine(line, slopeX, y, past, true);
        line.beginDescFlatSlopeRight();
    } else if (type == LINE_DESC_STEEP_SLOPE_BOTTOM) {
        turnToLine(line, slopeX, y, past, true);
        line.beginDescSteepSlopeBottom();
    } else if (type == LINE_MEDIUM_1ST_ARC && except != EXCEPT_VERTICAL) {
        turnToCurve(line, tile.x, y, past, false, 0);
        line.beginMedium1stArc();
    } else if (type == LINE_MEDIUM_3RD_ARC && except != EXCEPT_HORIZONTAL) {
        turnToCurve(line, tile.x, y, past, true, 0xC000);
        line.beginMedium3rdArc();
    } else if (type == LINE_BIG_1ST_ARC_BOTTOM_RIGHT && except != EXCEPT_VERTICAL) {
        turnToCurve(line, tile.x - TILE_SIZE, y, past, false, 0);
        line.beginBig1stArc();
    } else if (type == LINE_BIG_3RD_ARC_BOTTOM_RIGHT && except != EXCEPT_HORIZONTAL) {
        turnToCurve(line, tile.x - TILE_SIZE, y, past, true, 0xC000);
        line.beginBig3rdArc();
    } else {
        return false;
    }
    return true;
}

// The same for the one down left; vertical lines are entered at the top, verticalY.
inline bool turnDownLeft(LineController& line, s32 type, const Vec2& tile, fx32 slopeX, fx32 y, fx32 verticalY, s32 past,
                         LineExcept except)
{
    if (type == LINE_ASC_SLOPE) {
        turnToLine(line, slopeX, y, past, true);
        line.beginAscSlope();
    } else if (type == LINE_CORNER && except != EXCEPT_VERTICAL) {
        turnToLine(line, tile.x + TILE_SIZE, verticalY, past, true);
        line.beginVerticalCorner();
    } else if (type == LINE_VERTICAL && except != EXCEPT_VERTICAL) {
        turnToLine(line, tile.x + TILE_SIZE, verticalY, past, true);
        line.beginVertical();
    } else if (type == LINE_ASC_FLAT_SLOPE_RIGHT) {
        turnToLine(line, slopeX, y, past, true);
        line.beginAscFlatSlopeRight();
    } else if (type == LINE_ASC_STEEP_SLOPE_TOP) {
        turnToLine(line, slopeX, y, past, true);
        line.beginAscSteepSlopeTop();
    } else if (type == LINE_MEDIUM_2ND_ARC && except != EXCEPT_HORIZONTAL) {
        turnToCurve(line, tile.x, y, past, false, 0x4000);
        line.beginMedium2ndArc();
    } else if (type == LINE_MEDIUM_4TH_ARC && except != EXCEPT_VERTICAL) {
        turnToCurve(line, tile.x, y, past, true, 0);
        line.beginMedium4thArc();
    } else if (type == LINE_BIG_2ND_ARC_TOP_RIGHT && except != EXCEPT_HORIZONTAL) {
        turnToCurve(line, tile.x - TILE_SIZE, tile.y - 2 * TILE_SIZE, past, false, 0x4000);
        line.beginBig2ndArc();
    } else if (type == LINE_BIG_4TH_ARC_TOP_RIGHT && except != EXCEPT_VERTICAL) {
        turnToCurve(line, tile.x - TILE_SIZE, tile.y - 2 * TILE_SIZE, past, true, 0);
        line.beginBig4thArc();
    } else {
        return false;
    }
    return true;
}

// Up right.
inline bool turnUpRight(LineController& line, s32 type, const Vec2& tile, fx32 y, s32 past, LineExcept except)
{
    if (type == LINE_ASC_SLOPE) {
        turnToLine(line, tile.x, y, past, false);
        line.beginAscSlope();
    } else if (type == LINE_CORNER && except != EXCEPT_HORIZONTAL) {
        turnToLine(line, tile.x, y, past, false);
        line.beginHorizontalCorner();
    } else if (type == LINE_HORIZONTAL && except != EXCEPT_HORIZONTAL) {
        turnToLine(line, tile.x, y, past, false);
        line.beginHorizontal();
    } else if (type == LINE_ASC_FLAT_SLOPE_LEFT) {
        turnToLine(line, tile.x, y, past, false);
        line.beginAscFlatSlopeLeft();
    } else if (type == LINE_ASC_STEEP_SLOPE_BOTTOM) {
        turnToLine(line, tile.x, y, past, false);
        line.beginAscSteepSlopeBottom();
    } else if (type == LINE_MEDIUM_2ND_ARC && except != EXCEPT_VERTICAL) {
        turnToCurve(line, tile.x, y, past, true, 0x8000);
        line.beginMedium2ndArc();
    } else if (type == LINE_MEDIUM_4TH_ARC && except != EXCEPT_HORIZONTAL) {
        turnToCurve(line, tile.x, y, past, false, 0xC000);
        line.beginMedium4thArc();
    } else if (type == LINE_BIG_2ND_ARC_BOTTOM_LEFT && except != EXCEPT_VERTICAL) {
        turnToCurve(line, tile.x, y, past, true, 0x8000);
        line.beginBig2ndArc();
    } else if (type == LINE_BIG_4TH_ARC_BOTTOM_LEFT && except != EXCEPT_HORIZONTAL) {
        turnToCurve(line, tile.x, y, past, false, 0xC000);
        line.beginBig4thArc();
    } else {
        return false;
    }
    return true;
}

// Down right.
inline bool turnDownRight(LineController& line, s32 type, const Vec2& tile, fx32 y, s32 past, LineExcept except)
{
    if (type == LINE_DESC_SLOPE) {
        turnToLine(line, tile.x, y, past, false);
        line.beginDescSlope();
    } else if (type == LINE_DESC_FLAT_SLOPE_LEFT) {
        turnToLine(line, tile.x, y, past, false);
        line.beginDescFlatSlopeLeft();
    } else if (type == LINE_DESC_STEEP_SLOPE_TOP) {
        turnToLine(line, tile.x, y, past, false);
        line.beginDescSteepSlopeTop();
    } else if (type == LINE_MEDIUM_1ST_ARC && except != EXCEPT_HORIZONTAL) {
        turnToCurve(line, tile.x, y, past, true, 0x4000);
        line.beginMedium1stArc();
    } else if (type == LINE_MEDIUM_3RD_ARC && except != EXCEPT_VERTICAL) {
        turnToCurve(line, tile.x, y, past, false, 0x8000);
        line.beginMedium3rdArc();
    } else if (type == LINE_BIG_1ST_ARC_TOP_LEFT && except != EXCEPT_HORIZONTAL) {
        turnToCurve(line, tile.x, tile.y - 2 * TILE_SIZE, past, true, 0x4000);
        line.beginBig1stArc();
    } else if (type == LINE_BIG_3RD_ARC_TOP_LEFT && except != EXCEPT_VERTICAL) {
        turnToCurve(line, tile.x, tile.y - 2 * TILE_SIZE, past, false, 0x8000);
        line.beginBig3rdArc();
    } else {
        return false;
    }
    return true;
}
