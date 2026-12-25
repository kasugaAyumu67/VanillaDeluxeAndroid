// ov000
#include "Physics/TileSensor.hpp"
#include "Game/Stage.hpp"

// Ceilings, and the blocks that are hit from below.

void CollisionMgr::switchTopModifier(TileType type)
{
    u32 flags = type & (TILE_SURFACE | TILE_ID);
    u8 modifier = tileModifiers[TILE_MODIFIER(flags)];
    if (topModifier > modifier) {
        topModifier = modifier;
        topModifierFlags = flags;
    }
}

inline fx32 CollisionMgr::getTopSensorY() const
{
    if (topSensor->flags & SENSOR_LINE)
        return ((const LineSensorH*)topSensor)->y;
    return ((const PointSensor*)topSensor)->y;
}

// The tile at a place. When only the flat end of a ceiling slope is there, the slope may start right below.
static inline TileType findCeilingSlope(u16 tileX, fx32& y)
{
    TileType type = CollisionMgr::getTileTypeAbs(tileX, TILE_PIXEL(y));
    if ((type & (TILE_CEILING_SLOPE | TILE_ID)) == TILE_CEILING_SLOPE_EDGE) {
        fx32 belowY = (y + FX32(1)) & ~0xFFFF;
        TileType below = CollisionMgr::getTileTypeAbs(tileX, TILE_PIXEL(belowY));
        if (below & TILE_CEILING_SLOPE) {
            type = below;
            y = belowY;
        }
    }
    return type;
}

static inline fx32 getSurface(const CollisionMgr::SlopeLine& line, fx32 x)
{
    return line.base + FX_Mul(x & 0xFFFF, line.slope);
}

CollisionMgr::Result CollisionMgr::topSensorScanSlopeInverted(SensorFlags flags)
{
    fx32 positionY = linkedPosition->y;
    fx32 x = linkedPosition->x;
    const fx32 sensorY = -positionY - getTopSensorY();
    fx32 y = sensorY;
    TileType type = findCeilingSlope(TILE_PIXEL(x), y);
    if (!(type & TILE_CEILING_SLOPE))
        return NOTHING;

    fx32 surface = getSurface(attachedCeilingLines[type & TILE_ID], x);
    linkedPosition->y = positionY + (sensorY - ((y & ~0xFFFF) + surface + 1));
    ceilingSlopeType = type;
    Result result = type == TILE_CEILING_SLOPE_EDGE ? CEILING_TILE : CEILING_SLOPE;
    switchTopModifier(type);
    return result;
}

CollisionMgr::Result CollisionMgr::topSensorScanSlope(SensorFlags flags)
{
    fx32 positionY = linkedPosition->y;
    fx32 x = linkedPosition->x;
    fx32 y = -positionY - getTopSensorY();
    TileType type = findCeilingSlope(TILE_PIXEL(x), y);
    if (!(type & TILE_CEILING_SLOPE))
        return NOTHING;

    fx32 surface = getSurface(ceilingLines[type & TILE_ID], x);
    if ((y & 0xFFFF) > surface - 1)
        return NOTHING;
    if (!(flags & SENSOR_DONT_MOVE)) {
        linkedPosition->y = positionY + (y - ((y & ~0xFFFF) + surface + 1));
        ceilingSlopeType = type;
    }
    Result result = type == TILE_CEILING_SLOPE_EDGE ? CEILING_TILE : CEILING_SLOPE;
    switchTopModifier(type);
    return result;
}

// Out of the ceiling: down to the end of the solid part, which is half a tile or a whole one.
void CollisionMgr::topSensorAdjustPosition(Result result, fx32 y, SensorFlags flags)
{
    if (flags & SENSOR_DONT_MOVE)
        return;

    fx32 sizeMask;
    if (result & CEILING_PARTIAL)
        sizeMask = 0x7000;
    else if (result != NOTHING)
        sizeMask = 0xF000;
    else
        return;

    fx32 newY = -linkedPosition->y;
    fx32 push = sizeMask - (-(linkedPosition->y + y) & sizeMask);
    if (push > 0)
        newY = (newY + push) & ~0xFFF;
    linkedPosition->y = -newY;
}

CollisionMgr::Result CollisionMgr::topSensorBlockScan(fx32 x, fx32 y, SensorFlags flags, BlockTrigger* trigger)
{
    u16 tileX = TILE_PIXEL(linkedPosition->x + x);
    u16 tileY = TILE_PIXEL(-(linkedPosition->y + y));
    fx32 left = getTileLeft(tileX);
    fx32 top = getTileTop(tileY);
    Result result = NOTHING;

    if (cacheTilePosition(tileX, tileY)) {
        TileType type = applyIgnoreBlocks(getTileTypeAbs(tileX, tileY));
        Vec3 position(tileX << 12, -(tileY << 12), 0);

        bool hittable = true;
        if (type & TILE_INVISIBLE_BLOCK)
            hittable = linkedVelocity->y > 0 && (tileY & 0xF) >= 8;

        if (hittable) {
            if (type & TILE_QUESTION_BLOCK) {
                if (flags & SENSOR_QUESTION_BLOCKS) {
                    hitBlock(left, top, type & 0x3F, Block::QUESTION, Block::UPWARDS, false);
                    result |= BLOCK_HIT | CEILING_TILE;
                }
            } else if (type & TILE_BRICK) {
                if (isBrickHit(type, flags)) {
                    if (hitBlock(left, top, type & TILE_ID, Block::BRICK, Block::UPWARDS, false))
                        result |= BLOCK_HIT;
                    else
                        result |= CEILING_DESTROYED;
                    if (flags & SENSOR_BREAK_SOUND)
                        SND::playSFX(SFX_BREAK_BLOCK, &position);
                } else if (flags & SENSOR_BRICKS_SMALL) {
                    hitBlock(left, top, type & TILE_ID, Block::BRICK, Block::UPWARDS, true);
                    result |= BLOCK_HIT;
                }
            }
        }
    }

    if (trigger != NULL && trigger->tileType != TILE_EMPTY) {
        hitWaitingBlock(*trigger, Block::UPWARDS);
        trigger->tileType = TILE_EMPTY;
    }
    return result;
}

CollisionMgr::Result CollisionMgr::topSensorScan(fx32 x, fx32 y, SensorFlags flags)
{
    u16 tileX = TILE_PIXEL(linkedPosition->x + x);
    u16 tileY = TILE_PIXEL(-(linkedPosition->y + y));
    fx32 left = getTileLeft(tileX);
    fx32 top = getTileTop(tileY);
    Result result = NOTHING;
    if (!cacheTilePosition(tileX, tileY))
        return result;

    TileType type = applyIgnoreBlocks(getTileTypeAbs(tileX, tileY));
    Vec3 center(left + HALF_TILE, top - HALF_TILE, 0);

    if (isCoinOutline(type)) {
        if (flags & SENSOR_COIN_OUTLINES)
            Stage::stageLayout->fillCoinOutline(type, tileX, tileY);
        return result;
    }
    if (type & TILE_COIN) {
        if (flags & SENSOR_COINS)
            collectCoin(tileX, tileY, type, center);
        else if (flags & SENSOR_BUMP_COINS)
            Block::hitCoin(left, top, playerID);
        return result;
    }

    if (type & TILE_HARMFUL && (type & TILE_HARMFUL_ALL_AROUND || (u32)(type & TILE_SPIKE_DIRECTION) == DAMAGE_TILE_SPIKES_DOWN))
        touchHarmfulTile(type, DAMAGE_TOP);
    else if (type & TILE_ANY_CEILING)
        damageFlags |= DAMAGE_SHIELDED;

    if (flags & SENSOR_DESTROY_BLOCKS && type & TILE_ANY_BLOCK && (!(type & TILE_INVISIBLE_BLOCK) || linkedVelocity->y > 0)) {
        destroyBlock(left, top, type, Block::UPWARDS, flags, center);
        return CEILING_DESTROYED;
    }

    if (type & TILE_ANY_CEILING) {
        if (type & (TILE_QUESTION_BLOCK | TILE_BRICK))
            result |= BLOCK_HIT;
        if (type & TILE_BRICK) {
            if (flags & SENSOR_THROUGH_BROKEN)
                type = TILE_EMPTY;
        } else if (type & TILE_ENTRANCE && flags & SENSOR_PIPES) {
            Pipe::hit(type, tileX, tileY, Block::DOWNWARDS, playerID);
        }

        if (!(type & TILE_INVISIBLE_BLOCK) || linkedVelocity->y > 0) {
            if (type & TILE_PARTIAL) {
                if (getSolidQuarter(type, tileX, tileY)) {
                    result |= CEILING_PARTIAL;
                    switchTopModifier(type);
                }
            } else {
                result |= CEILING_TILE;
                switchTopModifier(type);
            }
        }
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateTopSensorLine(const LineSensorH& sensor, SensorFlags flags)
{
    fx32 left = MATH_MIN(sensor.left, sensor.right);
    fx32 right = MATH_MAX(sensor.left, sensor.right);
    fx32 y = sensor.y;

    // It breaks through only if nothing above it is left.
    Result result = NOTHING;
    s32 ceilings = 0;
    s32 destroyed = 0;
    for (fx32 x = left; x < right; x += TILE_SIZE) {
        result |= topSensorScan(x, y, flags);
        if (result & CEILING_DESTROYED)
            destroyed++;
        if (result & CEILING_ANY)
            ceilings++;
    }
    result |= topSensorScan(right, y, flags);
    if (result & CEILING_DESTROYED)
        destroyed++;
    if (result & CEILING_ANY)
        ceilings++;

    forgetCachedTile();
    y = sensor.y;
    if (result & BLOCK_HIT) {
        left -= FX32(1);
        right += FX32(1);
        result &= ~BLOCK_HIT;
    }

    BlockTrigger trigger;
    trigger.tileType = TILE_EMPTY;
    for (fx32 x = left; x < right; x += TILE_SIZE) {
        result |= topSensorBlockScan(x, y, flags, &trigger);
        if (result & CEILING_DESTROYED)
            destroyed++;
    }
    result |= topSensorBlockScan(right, y, flags, &trigger);
    if (result & CEILING_DESTROYED)
        destroyed++;
    if (trigger.tileType != TILE_EMPTY)
        hitWaitingBlock(trigger, Block::UPWARDS);

    topSensorAdjustPosition(result, y, flags);
    if (ceilings != destroyed)
        result &= ~CEILING_DESTROYED;
    return result;
}

CollisionMgr::Result CollisionMgr::updateTopSensorPoint(const PointSensor& sensor, SensorFlags flags)
{
    Result result = topSensorScan(sensor.x, sensor.y, flags) & ~BLOCK_HIT;
    forgetCachedTile();

    BlockTrigger trigger;
    trigger.tileType = TILE_EMPTY;
    result |= topSensorBlockScan(sensor.x, sensor.y, flags, &trigger);
    if (trigger.tileType != TILE_EMPTY)
        hitWaitingBlock(trigger, Block::UPWARDS);

    topSensorAdjustPosition(result, sensor.y, flags);
    return result;
}

CollisionMgr::Result CollisionMgr::updateTopSensor(Result bottomResult)
{
    forgetCachedTile();
    Result result = NOTHING;
    lastTopModifier = topModifier;
    topModifier = MODIFIER_UNSET;
    topModifierFlags = 0;
    damageFlags &= ~DAMAGE_TOP;
    head[Collider::SIDE_BOTTOM] = NULL;

    if (topSensor != NULL) {
        SensorFlags flags = topSensor->flags;
        if (ignoreBlocks)
            flags &= ~SENSOR_PIPES;
        if (bottomResult & GROUND_ANY)
            flags |= SENSOR_ONLY_LOOK;

        result = topSensorScanSlope(flags);
        if (result == NOTHING) {
            ceilingSlopeType = SLOPE_EDGE;
            if (flags & SENSOR_LINE)
                result = updateTopSensorLine(*(const LineSensorH*)topSensor, flags);
            else
                result = updateTopSensorPoint(*(const PointSensor*)topSensor, flags);

            if (!(flags & SENSOR_NO_COLLIDERS)) {
                Result found = (this->*topSensorSolver)(flags, 0);
                if (found != NOTHING) {
                    result &= ~CEILING_ANY;
                    result |= found;
                }
            }
        }
    }

    if (damageFlags & DAMAGE_SHIELDED)
        damageFlags &= ~(DAMAGE_SHIELDED | DAMAGE_TOP);
    collisionResult &= ~(BLOCK_HIT | CEILING_DESTROYED | CEILING_ANY);
    collisionResult |= result;
    return result;
}
