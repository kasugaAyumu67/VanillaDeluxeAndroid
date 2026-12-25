#include "Game/StageActor.hpp"
#include "Physics/CollisionMgr.hpp"

// The slopes of the ground.

inline CollisionMgr::Result CollisionMgr::finishSlopeScan(Result result, bool onSlope, u16 tileX, u16 tileY, TileType type)
{
    followSlope = onSlope;
    slopeTileX = tileX;
    slopeTileY = tileY;
    if (result & GROUND_SLOPE && bottomTileType == TILE_EMPTY)
        bottomTileType = type;
    return result;
}

CollisionMgr::Result CollisionMgr::bottomSensorScanSlope(SensorFlags flags, bool searchSlopes)
{
    fx32 y = -linkedPosition->y;
    fx32 x = linkedPosition->x;
    bool leftwards = linkedVelocity->x < 0;
    bool wasUphill = isGroundUphillAbs();
    u8 lastSlopeType = groundSlopeType;
    u16 tileX = TILE_PIXEL(x & ~0xFFFF);
    u16 tileY = TILE_PIXEL(y & ~0xFFFF);

    TileType type = getTileTypeAbs(tileX, tileY);
    if (type == TILE_SOLID_ON_TOP || type == TILE_SOLID) {
        // The game leaves slopeTileX and slopeTileY with what happens to be on the stack.
        return NOTHING;
    }

    bool lookBelow = true;
    if (tileX != slopeTileX || tileY != slopeTileY) {
        lastStackedSlope = stackedSlope;
        stackedSlope = false;
        if (tileY > slopeTileY && slopeGoesUpRight[lastSlopeType] != slopeGoesUpRight[type & TILE_ID])
            lookBelow = false;
    }
    if ((type & TILE_SURFACE) == TILE_STACKED_SLOPE)
        stackedSlope = true;

    // Going downhill one can be in the empty tile above the slope: try from the end of the tile, then go on 4 pixels lower.
    s32 tries = 1;
    bool below = false;
    if (lookBelow && linkedVelocity->y <= 0 && followSlope) {
        y = (y & ~0xFFFF) + 0xFFFF;
        tries = 2;
        below = true;
    }

    const fx32 firstY = y;
    const u16 firstTileY = tileY;
    const fx32 inTileX = x & 0xFFFF;
    u16 lastTileY = tileY;

    for (;;) {
        for (s32 i = 0; i < tries; i++) {
            if (lastStackedSlope && getTileTypeAbs(tileX, tileY - 16) & TILE_SLOPE)
                type = TILE_SLOPE_EDGE;

            if (type & TILE_SLOPE) {
                if ((type & (TILE_SLOPE | TILE_ID)) == TILE_SLOPE_EDGE) {
                    // A slope may end right above.
                    fx32 aboveY = (y & ~0xFFFF) - 1;
                    u16 aboveTileY = TILE_PIXEL(aboveY & ~0xFFFF);
                    TileType above = getTileTypeAbs(tileX, aboveTileY);
                    if (above & TILE_SLOPE) {
                        type = above;
                        y = aboveY;
                        tileY = aboveTileY;
                        lastTileY = aboveTileY;
                    }
                }

                u32 slope = type & TILE_ID;
                fx32 surface = groundLines[slope].base + FX_Mul(inTileX, groundLines[slope].slope);
                if ((y & 0xFFFF) >= surface - 1) {
                    Result other = calculateSlopeCollision(type, flags);
                    if (other != NOTHING)
                        return finishSlopeScan(other & SLOPE_BLOCKED, false, tileX, lastTileY, type);

                    Result result = GROUND_SLOPE;
                    if (type & TILE_SOLID_ON_TOP)
                        result |= ON_ONE_WAY;
                    else
                        flags &= ~(SENSOR_RISING | SENSOR_ON_SLOPE);

                    if (flags & SENSOR_ON_SLOPE && owner != NULL && linkedVelocity->y > 0) {
                        // Was it below the slope in the frame before?
                        Vec2 fromSlope = rotate(owner->lastPosition.x - ((tileX << 12) + slopePoints[slope].x),
                                                owner->lastPosition.y - ((-tileY << 12) + slopePoints[slope].y),
                                                -groundAngles[slope][0]);
                        if (fromSlope.y > -FX32(1)) {
                            linkedVelocity->y = -FX32(0.03125);
                            flags &= ~SENSOR_ON_SLOPE;
                            result |= GROUND_BELOW_SLOPE;
                        }
                    }

                    if (!(flags & (SENSOR_DONT_MOVE | SENSOR_ON_SLOPE))) {
                        fx32 surfaceY = (y & ~0xFFFF) + surface;
                        if (surfaceY + linkedPosition->y > FX32(12))
                            return finishSlopeScan(result, false, tileX, lastTileY, type);
                        linkedPosition->y = -surfaceY;
                        groundSlopeType = slope;
                        if (slope == SLOPE_EDGE)
                            slopeDirection = SLOPE_NONE;
                        else
                            slopeDirection = isGroundUphill(leftwards);
                    } else {
                        groundSlopeType = SLOPE_EDGE;
                        slopeDirection = SLOPE_NONE;
                    }

                    switchBottomModifier(type);
                    if (lastSlopeType != SLOPE_EDGE && wasUphill != isGroundUphillAbs())
                        changeFlags |= SLOPE_TURNED;
                    if (bottomModifier == MODIFIER_STAIRS)
                        linkedVelocity->y = 0;
                    return finishSlopeScan(result, true, tileX, lastTileY, type);
                }
            }

            if (type & TILE_ANY_GROUND)
                break;
            if (below) {
                below = false;
                y += FX32(4);
                tileY = TILE_PIXEL(y & ~0xFFFF);
                lastTileY = tileY;
                type = getTileTypeAbs(tileX, tileY);
            }
        }

        if (!searchSlopes)
            break;
        searchSlopes = false;

        // Go on as if the slope in the next tile, or the one above that, reached here.
        s32 side = 0;
        u16 nextTileX = tileX + 16;
        if ((x & 0xF000) < HALF_TILE) {
            nextTileX = tileX - 16;
            side = 1;
        }
        tileY = firstTileY;
        y = firstY;

        s32 index = 0;
        TileType neighbor = getTileTypeAbs(nextTileX, firstTileY);
        do {
            type = extendNeighborSlope(neighbor, x & 0xF000, index, side);
        } while (type == TILE_EMPTY && ++index < 4);
        if (type == TILE_EMPTY) {
            neighbor = getTileTypeAbs(nextTileX, firstTileY - 16);
            do {
                type = extendNeighborSlope(neighbor, x & 0xF000, index, side);
            } while (type == TILE_EMPTY && ++index < 8);
        }
        if (type == TILE_EMPTY)
            break;
    }
    return finishSlopeScan(NOTHING, false, tileX, lastTileY, type);
}

TileType CollisionMgr::extendNeighborSlope(TileType neighbor, fx32 x, s32 index, s32 side)
{
    const NeighborSlope& slope = neighborSlopes[index][side];
    bool isNear = side != 0 ? x < slope.x : x >= slope.x;
    if (isNear && neighbor & TILE_SLOPE && (neighbor & TILE_ID) == slope.type)
        return (TileType)(neighbor & ~TILE_ID | slope.extendedType);
    return TILE_EMPTY;
}
