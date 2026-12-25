// ov000
#include "Physics/CollisionMgr.hpp"

// For what crawls along floors, walls and ceilings and around their corners. It is attached to a tile. In every frame it is
// moved to the surface of that tile (the ...Scan functions); when it has left the tile, the ...Move functions decide on
// which side of which tile it goes on.

#define TILE_SOLID_CORNER (TILE_ANY_SOLID & ~TILE_SLOPE_FILLING)
#define TILE_FLOOR (TILE_ANY_GROUND | TILE_SLOPE)
#define TILE_CEILING (TILE_ANY_CEILING | TILE_CEILING_SLOPE)

#define TILE_END 0xFFFF             // the last place in a tile

const u32 CollisionMgr::attachedLeftSlopes[2] = { TILE_SLOPE, TILE_CEILING_SLOPE };
const u32 CollisionMgr::attachedRightCorners[2] = { TILE_FLOOR, TILE_CEILING };
const u32 CollisionMgr::attachedLeftCorners[2] = { TILE_CEILING, TILE_FLOOR };
const u32 CollisionMgr::attachedRightSlopes[2] = { TILE_CEILING_SLOPE, TILE_SLOPE };

CollisionMgr::AttachedFunction CollisionMgr::attachedScanTable[4] = {
    &CollisionMgr::updateAttachedUpScan,
    &CollisionMgr::updateAttachedLeftScan,
    &CollisionMgr::updateAttachedDownScan,
    &CollisionMgr::updateAttachedRightScan
};

CollisionMgr::AttachedFunction CollisionMgr::attachedMoveTable[4] = {
    &CollisionMgr::updateAttachedUpMove,
    &CollisionMgr::updateAttachedLeftMove,
    &CollisionMgr::updateAttachedDownMove,
    &CollisionMgr::updateAttachedRightMove
};

inline void CollisionMgr::setSurfaceDirection(u8 direction)
{
    surfaceDirection = direction;
    surfaceAngle = direction << 14;
}

CollisionMgr::Result CollisionMgr::updateAttachedRightMove()
{
    u16 tileX = TILE_PIXEL(linkedPosition->x & ~0xFFFF);
    u16 tileY = TILE_PIXEL(-linkedPosition->y & ~0xFFFF);
    u16 nextX = tileX + 16;
    Result result = NOTHING;

    if (getTileTypeAbs(nextX, tileY) & attachedRightCorners[moveDirection]) {
        if (moveDirection != 0) {
            setSurfaceDirection(DOWN);
            linkedPosition->y = -((tileY << 12) + TILE_END);
            result = CEILING_TILE;
        } else {
            setSurfaceDirection(UP);
            linkedPosition->y = -tileY << 12;
            result = GROUND_TILE;
        }
        linkedPosition->x = (tileX << 12) + TILE_SIZE;
        setAttachedTileAbs(nextX, tileY);
    } else if (getTileTypeAbs(tileX, tileY) & attachedRightSlopes[moveDirection]) {
        if (moveDirection != 0) {
            setSurfaceDirection(UP);
            result = WALL_CLIP_LEFT;
        } else {
            setSurfaceDirection(DOWN);
            result = WALL_CLIP_RIGHT;
        }
        linkedPosition->x = (tileX << 12) + TILE_END;
        setAttachedTileAbs(tileX, attachedTileY);
    } else if (!(getTileTypeAbs(tileX, tileY) & TILE_SOLID_CORNER)) {
        if (moveDirection != 0) {
            setSurfaceDirection(UP);
            linkedPosition->y = -attachedTileY << 12;
            result = WALL_CLIP_LEFT;
        } else {
            setSurfaceDirection(DOWN);
            linkedPosition->y = -((attachedTileY << 12) + TILE_END);
            result = WALL_CLIP_RIGHT;
        }
        linkedPosition->x = (tileX << 12) + TILE_END;
        setAttachedTileAbs(tileX, attachedTileY);
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateAttachedRightScan()
{
    damageFlags &= ~DAMAGE_LEFT;
    linkedPosition->x -= FX32(1);
    Result result = sideSensorScan(0, 0, sideSensor->flags & ~SENSOR_ANY_BLOCK, 1, 1);
    collisionResult &= ~(BLOCK_HIT | WALL_CLIP_RIGHT | WALL_CLIP_LEFT);
    collisionResult |= result;
    if (result != NOTHING) {
        linkedPosition->x &= ~0xFFF;
        linkedPosition->x |= 0xFFF;
        surfaceAngle = -0x4000;
        setAttachedTile(linkedPosition->x, linkedPosition->y);
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateAttachedLeftMove()
{
    u16 tileX = TILE_PIXEL(linkedPosition->x & ~0xFFFF);
    u16 tileY = TILE_PIXEL(-linkedPosition->y & ~0xFFFF);
    u16 nextX = tileX - 16;
    Result result = NOTHING;

    if (getTileTypeAbs(nextX, tileY) & attachedLeftCorners[moveDirection]) {
        if (moveDirection != 0) {
            setSurfaceDirection(UP);
            linkedPosition->y = -tileY << 12;
            result = GROUND_TILE;
        } else {
            setSurfaceDirection(DOWN);
            linkedPosition->y = -((tileY << 12) + TILE_END);
            result = CEILING_TILE;
        }
        linkedPosition->x = (tileX << 12) - 1;
        setAttachedTileAbs(nextX, tileY);
    } else if (getTileTypeAbs(tileX, tileY) & attachedLeftSlopes[moveDirection]) {
        if (moveDirection == 0) {
            setSurfaceDirection(UP);
            result = GROUND_TILE;
        } else {
            setSurfaceDirection(DOWN);
            result = CEILING_TILE;
        }
        linkedPosition->x = tileX << 12;
        setAttachedTileAbs(tileX, attachedTileY);
    } else if (!(getTileTypeAbs(tileX, tileY) & TILE_SOLID_CORNER)) {
        if (moveDirection != 0) {
            setSurfaceDirection(DOWN);
            linkedPosition->y = -((attachedTileY << 12) + TILE_END);
            result = CEILING_TILE;
        } else {
            setSurfaceDirection(UP);
            linkedPosition->y = -attachedTileY << 12;
            result = GROUND_TILE;
        }
        linkedPosition->x = tileX << 12;
        setAttachedTileAbs(tileX, attachedTileY);
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateAttachedLeftScan()
{
    damageFlags &= ~DAMAGE_RIGHT;
    linkedPosition->x += FX32(1);
    Result result = sideSensorScan(0, 0, sideSensor->flags & ~SENSOR_ANY_BLOCK, 0, 0);
    collisionResult &= ~(BLOCK_HIT | WALL_CLIP_RIGHT | WALL_CLIP_LEFT);
    collisionResult |= result;
    if (result != NOTHING) {
        linkedPosition->x &= ~0xFFF;
        surfaceAngle = 0x4000;
        setAttachedTile(linkedPosition->x, linkedPosition->y);
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateAttachedDownMove()
{
    u16 tileX = TILE_PIXEL(linkedPosition->x & ~0xFFFF);
    u16 tileY = TILE_PIXEL(-linkedPosition->y & ~0xFFFF);
    Result result = NOTHING;

    TileType type = tileY > attachedTileY ? getTileTypeAbs(tileX, tileY) : getTileTypeAbs(tileX, tileY + 16);
    if (type & TILE_SOLID_CORNER) {
        if (moveDirection != 0) {
            setSurfaceDirection(LEFT);
            linkedPosition->x = tileX << 12;
            result = WALL_CLIP_RIGHT;
        } else {
            setSurfaceDirection(RIGHT);
            linkedPosition->x = (tileX << 12) + TILE_END;
            result = WALL_CLIP_LEFT;
        }
        if (tileY > attachedTileY) {
            setAttachedTileAbs(tileX, tileY);
        } else {
            linkedPosition->y = -(tileY + 16) << 12;
            setAttachedTileAbs(tileX, tileY + 16);
        }
    } else if (tileY > attachedTileY && getTileTypeAbs(tileX, tileY) == TILE_EMPTY &&
               getTileTypeAbs(tileX, attachedTileY) & TILE_CEILING) {
        // Down along a slope: back up to it.
        fx32 y = linkedPosition->y;
        linkedPosition->y = y + TILE_SIZE;
        result = updateAttachedDownScan();
        if (result == NOTHING)
            linkedPosition->y = y;
        setAttachedTileAbs(tileX, attachedTileY);
    } else if (!(getTileTypeAbs(tileX, tileY) & TILE_CEILING)) {
        if (moveDirection != 0) {
            setSurfaceDirection(RIGHT);
            linkedPosition->x = (attachedTileX << 12) + TILE_END;
            result = WALL_CLIP_LEFT;
        } else {
            setSurfaceDirection(LEFT);
            linkedPosition->x = attachedTileX << 12;
            result = WALL_CLIP_RIGHT;
        }
        linkedPosition->y = -((tileY << 12) + TILE_END);
        setAttachedTileAbs(attachedTileX, tileY);
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateAttachedDownScan()
{
    forgetCachedTile();
    damageFlags &= ~DAMAGE_TOP;
    SensorFlags flags = topSensor->flags & ~SENSOR_ANY_BLOCK;
    Result result = topSensorScanSlopeInverted(flags);
    if (result == NOTHING) {
        ceilingSlopeType = SLOPE_EDGE;
        result = topSensorScan(0, 0, flags);
        topSensorAdjustPosition(result, 0, flags);
    }
    collisionResult &= ~(BLOCK_HIT | CEILING_ANY);
    collisionResult |= result;
    if (result != NOTHING) {
        surfaceAngle = ceilingAngles[ceilingSlopeType][0];
        setAttachedTile(linkedPosition->x, linkedPosition->y);
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateAttachedUpMove()
{
    u16 tileX = TILE_PIXEL(linkedPosition->x & ~0xFFFF);
    u16 tileY = TILE_PIXEL(-linkedPosition->y & ~0xFFFF);
    Result result = NOTHING;

    TileType type = tileY < attachedTileY ? getTileTypeAbs(tileX, tileY) : getTileTypeAbs(tileX, tileY - 16);
    if (type & TILE_SOLID_CORNER) {
        if (moveDirection != 0) {
            setSurfaceDirection(RIGHT);
            linkedPosition->x = (tileX << 12) + TILE_END;
            result = WALL_CLIP_LEFT;
        } else {
            setSurfaceDirection(LEFT);
            linkedPosition->x = (tileX << 12) + 0xFFF;
            result = WALL_CLIP_RIGHT;
        }
        if (tileY < attachedTileY) {
            setAttachedTileAbs(tileX, tileY);
        } else {
            linkedPosition->y = -((tileY << 12) - 1);
            setAttachedTileAbs(tileX, tileY - 1);
        }
    } else if (tileY < attachedTileY && getTileTypeAbs(tileX, attachedTileY) & TILE_FLOOR) {
        // Up along a slope: back down to it.
        fx32 y = linkedPosition->y;
        linkedPosition->y = y - TILE_SIZE;
        result = updateAttachedUpScan();
        if (result == NOTHING)
            linkedPosition->y = y;
        setAttachedTileAbs(tileX, attachedTileY);
    } else if (!(getTileTypeAbs(tileX, tileY) & TILE_FLOOR)) {
        if (moveDirection != 0) {
            setSurfaceDirection(LEFT);
            linkedPosition->x = attachedTileX << 12;
            result = WALL_CLIP_RIGHT;
        } else {
            setSurfaceDirection(RIGHT);
            linkedPosition->x = (attachedTileX << 12) + TILE_END;
            result = WALL_CLIP_LEFT;
        }
        linkedPosition->y = -(tileY << 12);
        setAttachedTileAbs(attachedTileX, tileY);
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateAttachedUpScan()
{
    damageFlags &= ~DAMAGE_BOTTOM;
    SensorFlags flags = bottomSensor->flags & ~SENSOR_ANY_BLOCK;
    Result result = bottomSensorScanSlope(flags, false);
    if (result == NOTHING) {
        groundSlopeType = SLOPE_EDGE;
        result = bottomSensorScan(0, 0, flags);
    }
    collisionResult &= ~(BLOCK_HIT | BRICK_HIT | GROUND_ANY);
    collisionResult |= result;
    if (result != NOTHING) {
        surfaceAngle = groundAngles[groundSlopeType][0];
        setAttachedTile(linkedPosition->x, linkedPosition->y);
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateAttached()
{
    damageTileType = DAMAGE_TILE_NONE;
    u16 tileX = TILE_PIXEL(linkedPosition->x & ~0xFFFF);
    u16 tileY = TILE_PIXEL(-linkedPosition->y & ~0xFFFF);
    Result result = NOTHING;
    if (tileX != attachedTileX || tileY != attachedTileY)
        result = (this->*attachedMoveTable[surfaceDirection])();
    if (result == NOTHING)
        result = (this->*attachedScanTable[surfaceDirection])();
    return result;
}

// Turns around at a position. When that is around a corner, it comes to the side it was on before. Exactly in the middle
// of a tile's side the half of the tile decides.
void CollisionMgr::updateAttachedDirection(const Vec2& position)
{
    Vec2 to(position);
    Vec2 from(linkedPosition->x, linkedPosition->y);

    switch (surfaceDirection) {
    case UP:
        if (from.y != to.y) {
            if (from.y > to.y) {
                if ((from.x & 0xFFFF) < HALF_TILE)
                    surfaceDirection = from.x >= to.x ? LEFT : RIGHT;
                else
                    surfaceDirection = from.x > to.x ? LEFT : RIGHT;
            } else {
                surfaceDirection = from.x > to.x ? RIGHT : LEFT;
            }
        }
        break;
    case LEFT:
        if (from.x != to.x) {
            if (from.x > to.x) {
                surfaceDirection = from.y > to.y ? UP : DOWN;
            } else {
                if ((-from.y & 0xFFFF) < HALF_TILE)
                    surfaceDirection = from.y > to.y ? DOWN : UP;
                else
                    surfaceDirection = from.y >= to.y ? DOWN : UP;
            }
        }
        break;
    case DOWN:
        if (from.y != to.y) {
            if (from.y < to.y) {
                if ((from.x & 0xFFFF) < HALF_TILE)
                    surfaceDirection = from.x >= to.x ? LEFT : RIGHT;
                else
                    surfaceDirection = from.x > to.x ? LEFT : RIGHT;
            } else {
                surfaceDirection = from.x > to.x ? RIGHT : LEFT;
            }
        }
        break;
    case RIGHT:
        if (from.x != to.x) {
            if (from.x < to.x) {
                surfaceDirection = from.y >= to.y ? UP : DOWN;
            } else {
                if ((-from.y & 0xFFFF) < HALF_TILE)
                    surfaceDirection = from.y > to.y ? DOWN : UP;
                else
                    surfaceDirection = from.y >= to.y ? DOWN : UP;
            }
        }
        break;
    }

    linkedPosition->x = to.x;
    linkedPosition->y = to.y;
    moveDirection ^= 1;
    attachToTile(surfaceDirection, moveDirection);
}

void CollisionMgr::attachToTile(u8 surfaceDirection_, u8 moveDirection_)
{
    surfaceDirection = surfaceDirection_;
    moveDirection = moveDirection_;
    surfaceAngle = surfaceDirection_ << 14;
    setAttachedTile(linkedPosition->x, linkedPosition->y);
}

void CollisionMgr::restoreSurfaceDirection(u8 attached_, u8 moveDirection_)
{
    if (!attached && attached_)
        attachToTile(UP, moveDirection_);
    moveDirection = moveDirection_;
    attached = attached_;
}
