// ov010
#include "Physics/LineTurns.hpp"

// Straight lines end in the middle of a tile's side or at a corner. The position is in the next tile already, by less
// than the speed; so where it goes on backwards, curves count as passed by 1.

void LineController::crossDescendingSlope()
{
    Vec2 tile(position.x, getLineTileY(position.y));
    if (turnUpLeft(*this, getLineTile(tile), tile, tile.x, position.y, -1, EXCEPT_NONE))
        return;

    fx32 oldX = position.x;
    position.x = (oldX + TILE_SIZE) & -TILE_SIZE;
    switchDirection();
    if (!checkAscendingLine())
        return;
    position.x = oldX;
    switchDirection();

    tile.y -= TILE_SIZE;
    if (!turnDownLeft(*this, getLineTile(tile), tile, tile.x, tile.y - TILE_SIZE, tile.y - 1, -1, EXCEPT_NONE))
        beginFall();
}

void LineController::crossHorizontalRight()
{
    Vec2 tile(position.x, getLineTileY(position.y));
    getLineTile(tile);
    if (!checkDescendingLine())
        return;

    fx32 oldY = position.y;
    position.y = oldY + TILE_SIZE;
    if (!checkAscendingLine())
        return;
    position.y = oldY;

    tile.y += TILE_SIZE;
    getLineTile(tile);
    tile.x -= TILE_SIZE;
    tile.y -= TILE_SIZE;
    if (!turnDownLeft(*this, getLineTile(tile), tile, ((tile.x + TILE_SIZE) & -TILE_SIZE) - 1, position.y, position.y, 0,
                      EXCEPT_NONE))
        beginFall();
}

void LineController::crossAscendingSlope()
{
    Vec2 tile(position.x, getLineTileY(position.y));
    if (turnDownLeft(*this, getLineTile(tile), tile, tile.x, position.y, position.y, -1, EXCEPT_NONE))
        return;
    tile.y += TILE_SIZE;
    if (turnUpLeft(*this, getLineTile(tile), tile, tile.x, tile.y - TILE_SIZE, -1, EXCEPT_NONE))
        return;

    fx32 oldX = position.x;
    position.x = (oldX + TILE_SIZE) & -TILE_SIZE;
    switchDirection();
    if (!checkDescendingLine())
        return;
    position.x = oldX;
    switchDirection();
    beginFall();
}

void LineController::crossVerticalBottom()
{
    Vec2 tile(position.x, getLineTileY(position.y));
    getLineTile(tile);
    if (!checkAscendingLine())
        return;

    tile.x -= TILE_SIZE;
    if (turnUpLeft(*this, getLineTile(tile), tile, ((tile.x + TILE_SIZE) & -TILE_SIZE) - 1, position.y, 0, EXCEPT_NONE))
        return;

    fx32 oldY = position.y;
    position.y = oldY - TILE_SIZE;
    if (!checkDescendingLine())
        return;
    position.y = oldY;
    beginFall();
}

bool LineController::checkDescendingLine()
{
    Vec2 tile(position.x, getLineTileY(position.y));
    return !turnDownRight(*this, getLineTile(tile), tile, position.y, 0, EXCEPT_NONE);
}

bool LineController::checkAscendingLine()
{
    Vec2 tile(position.x, getLineTileY(position.y));
    return !turnUpRight(*this, getLineTile(tile), tile, position.y, 0, EXCEPT_NONE);
}

void LineController::fallState()
{
    position.x += velocity.x;
    velocity.y -= FX32(0.0625);
    if (velocity.y < -FX32(4))
        velocity.y = -FX32(4);
    position.y += velocity.y;
    attachToLine();
}

void LineController::idleState()
{
}
