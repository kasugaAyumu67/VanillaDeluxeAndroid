// ov010
#include "Physics/LineTurns.hpp"

// The quarters of large curves. Each ends at two corners of tiles; at both it looks at the three tiles around that the
// curve isn't in, first where the line goes on smoothly. The third one can only have lines that turn sharply.

void LineController::update4thArc(fx32 radius, fx32 step)
{
    if (!moveAlongCurve(*this, radius, step))
        return;

    s16 past = curveAngle - 0xC000;
    if (past < 0) {
        Vec2 tile(curveSource.x - TILE_SIZE, curveSource.y + TILE_SIZE);
        if (turnUpLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.y -= TILE_SIZE;
        if (turnDownLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, tile.y - 1, past,
                         EXCEPT_NONE))
            return;
        tile.x += TILE_SIZE;
        if (turnDownRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_HORIZONTAL))
            return;
        moveTo(*this, curveSource.x, curveSource.y);
        velocity.x = speed;
        velocity.y = 0;
        beginFall();
        return;
    }

    past = curveAngle;
    if (past >= 0) {
        Vec2 tile(curveSource.x + (radius - TILE_SIZE), curveSource.y + (radius + TILE_SIZE));
        if (turnUpLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.x += TILE_SIZE;
        if (turnUpRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.y -= TILE_SIZE;
        if (turnDownRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_VERTICAL))
            return;
        moveTo(*this, curveSource.x + radius, curveSource.y + radius);
        velocity.x = 0;
        velocity.y = speed;
        beginFall();
    }
}

void LineController::update3rdArc(fx32 radius, fx32 step)
{
    if (!moveAlongCurve(*this, radius, step))
        return;

    s16 past = curveAngle - 0x8000;
    if (past < 0) {
        Vec2 tile(curveSource.x, curveSource.y + (radius + TILE_SIZE));
        if (turnUpRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.x -= TILE_SIZE;
        if (turnUpLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.y -= TILE_SIZE;
        if (turnDownLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, tile.y - 1, past,
                         EXCEPT_VERTICAL))
            return;
        moveTo(*this, curveSource.x, curveSource.y + radius);
        switchDirection();
        velocity.x = 0;
        velocity.y = speed;
        beginFall();
        return;
    }

    past = curveAngle - 0xC000;
    if (past >= 0) {
        Vec2 tile(curveSource.x + radius, curveSource.y + TILE_SIZE);
        if (turnUpRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.y -= TILE_SIZE;
        if (turnDownRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.x -= TILE_SIZE;
        if (turnDownLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, tile.y - 1, past,
                         EXCEPT_HORIZONTAL))
            return;
        moveTo(*this, curveSource.x + radius, curveSource.y);
        velocity.x = speed;
        velocity.y = 0;
        beginFall();
    }
}

void LineController::update2ndArc(fx32 radius, fx32 step)
{
    if (!moveAlongCurve(*this, radius, step))
        return;

    s16 past = curveAngle - 0x4000;
    if (past < 0) {
        Vec2 tile(curveSource.x + radius, curveSource.y + radius);
        if (turnDownRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.y += TILE_SIZE;
        if (turnUpRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.x -= TILE_SIZE;
        s32 type = getLineTile(tile);
        if (type == LINE_VERTICAL) {
            // The game forgets to move it to the line's end.
            switchDirection();
            beginVertical();
            return;
        }
        if (turnUpLeft(*this, type, tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, past, EXCEPT_HORIZONTAL))
            return;
        moveTo(*this, curveSource.x + radius, curveSource.y + radius);
        switchDirection();
        velocity.x = speed;
        velocity.y = 0;
        beginFall();
        return;
    }

    past = curveAngle - 0x8000;
    if (past >= 0) {
        Vec2 tile(curveSource.x, curveSource.y);
        if (turnDownRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.x -= TILE_SIZE;
        if (turnDownLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, tile.y - 1, past,
                         EXCEPT_NONE))
            return;
        tile.y += TILE_SIZE;
        if (turnUpLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, past, EXCEPT_VERTICAL))
            return;
        moveTo(*this, curveSource.x, curveSource.y);
        switchDirection();
        velocity.x = 0;
        velocity.y = speed;
        beginFall();
    }
}

void LineController::update1stArc(fx32 radius, fx32 step)
{
    if (!moveAlongCurve(*this, radius, step))
        return;

    s16 past = curveAngle;
    if (past < 0) {
        Vec2 tile(curveSource.x + radius, curveSource.y);
        if (turnDownRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.x -= TILE_SIZE;
        if (turnDownLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, tile.y - 1, past,
                         EXCEPT_NONE))
            return;
        tile.x += TILE_SIZE;
        tile.y += TILE_SIZE;
        if (turnUpRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_VERTICAL))
            return;
        moveTo(*this, curveSource.x + radius, curveSource.y);
        velocity.x = 0;
        velocity.y = speed;
        beginFall();
        return;
    }

    past = curveAngle - 0x4000;
    if (past >= 0) {
        Vec2 tile(curveSource.x - TILE_SIZE, curveSource.y + radius);
        if (turnDownLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, tile.y - 1, past,
                         EXCEPT_NONE))
            return;
        tile.y += TILE_SIZE;
        if (turnUpLeft(*this, getLineTile(tile), tile, tile.x + TILE_SIZE - 1, tile.y - TILE_SIZE, past, EXCEPT_NONE))
            return;
        tile.x += TILE_SIZE;
        if (turnUpRight(*this, getLineTile(tile), tile, tile.y - TILE_SIZE, past, EXCEPT_HORIZONTAL))
            return;
        moveTo(*this, curveSource.x, curveSource.y + radius);
        switchDirection();
        velocity.x = speed;
        velocity.y = 0;
        beginFall();
    }
}
