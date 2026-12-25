#include "Game/Stage.hpp"
#include "Game/StageActor.hpp"
#include "Math/Math.hpp"
#include "Physics/TileSensor.hpp"

// The ground, apart from slopes: solid tiles, blocks that are stood on, and then colliders.

CollisionMgr::Result CollisionMgr::bottomSensorBlockScan(fx32 x, fx32 y, SensorFlags flags, BlockTrigger* trigger)
{
    u16 tileX = TILE_PIXEL(linkedPosition->x + x);
    u16 tileY = TILE_PIXEL(-(linkedPosition->y + y));
    TileType type = getTileTypeAbs(tileX, tileY);
    fx32 left = getTileLeft(tileX);
    fx32 top = getTileTop(tileY);
    Result result = NOTHING;

    if (cacheTilePosition(tileX, tileY)) {
        Vec3 position(tileX << 12, -(tileY << 12), 0);
        if (type & TILE_DONUT && !(flags & SENSOR_RISING)) {
            if (flags & SENSOR_DONUTS)
                Block::dropDonut(left, top, type & TILE_ID);
        } else if (type & TILE_QUESTION_BLOCK && !(type & TILE_INVISIBLE_BLOCK)) {
            if (flags & SENSOR_QUESTION_BLOCKS) {
                hitBlock(left, top, type & 0x3F, Block::QUESTION, Block::DOWNWARDS, false);
                result |= BLOCK_HIT;
            }
        } else if (type & TILE_BRICK) {
            if (isBrickHit(type, flags)) {
                if (hitBlock(left, top, type & TILE_ID, Block::BRICK, Block::DOWNWARDS, false))
                    result |= BLOCK_HIT;
                else if (flags & SENSOR_BREAK_SOUND)
                    SND::playSFX(SFX_BREAK_BLOCK, &position);
                if (type == TILE_BRICK_ONE_UP)
                    result |= BRICK_HIT_SMALL;
                result |= BRICK_HIT;
            } else if (flags & SENSOR_BRICKS_SMALL) {
                hitBlock(left, top, type & TILE_ID, Block::BRICK, Block::DOWNWARDS, true);
                result |= BLOCK_HIT;
            }
        }
    }

    if (trigger != NULL && trigger->tileType != TILE_EMPTY) {
        hitWaitingBlock(*trigger, Block::DOWNWARDS);
        trigger->tileType = TILE_EMPTY;
    }
    return result;
}

CollisionMgr::Result CollisionMgr::bottomSensorScan(fx32 x, fx32 y, SensorFlags flags)
{
    fx32 positionY = linkedPosition->y;
    fx32 sensorY = -(positionY + y);
    u16 tileX = TILE_PIXEL(linkedPosition->x + x);
    u16 tileY = TILE_PIXEL(sensorY);

    TileType type = getTileTypeAbs(tileX, tileY);
    if (type == TILE_BRICK_7)
        return NOTHING;

    Result result = NOTHING;
    TileType ground = TILE_ANY_GROUND;
    fx32 left = getTileLeft(tileX);
    fx32 depth = TILE_CORNER(tileY) << 12;
    fx32 top = -depth;
    if (bottomTileType == TILE_EMPTY)
        bottomTileType = type;
    if (flags & SENSOR_UNK4000)
        ground |= TILE_UNK400;
    if (flags & SENSOR_CEILING_SLOPES)
        ground |= TILE_CEILING_SLOPE;
    Vec3 center(left + HALF_TILE, top - HALF_TILE, 0);

    if (isCoinOutline(type)) {
        if (flags & SENSOR_COIN_OUTLINES)
            Stage::stageLayout->fillCoinOutline(type, tileX, tileY);
        return result;
    }
    if (type & TILE_COIN) {
        if (flags & SENSOR_COINS)
            collectCoin(tileX, tileY, type, center);
        return result;
    }

    if ((flags & SENSOR_STOMP_BLOCKS) == SENSOR_STOMP_BLOCKS) {
        if (type & TILE_ANY_BLOCK && !(type & TILE_INVISIBLE_BLOCK)) {
            destroyBlock(left, top, type, Block::DOWNWARDS, flags, center);
            result |= BRICK_HIT;
            if (!(flags & SENSOR_THROUGH_BROKEN))
                result |= GROUND_TILE;
            return result;
        }
        if (flags & SENSOR_PIPES && Pipe::canHit(type) && Pipe::hit(type, tileX, tileY, Block::UPWARDS, playerID) != -1)
            return result;
    }

    if (type & TILE_HARMFUL && (type & TILE_HARMFUL_ALL_AROUND || (u32)(type & TILE_SPIKE_DIRECTION) == DAMAGE_TILE_SPIKES_UP))
        touchHarmfulTile(type, DAMAGE_BOTTOM);
    else if (type & ground)
        damageFlags |= DAMAGE_SHIELDED;

    // What is only solid from above isn't when it is a slope: those have been looked at.
    if (!(type & (ground & ~(TILE_SOLID_ON_TOP | TILE_UNK400))) && (!(type & ground) || type & TILE_SLOPE))
        return result;

    if (type & (TILE_QUESTION_BLOCK | TILE_BRICK))
        result |= BLOCK_HIT;
    if (isBrickHit(type, flags) && flags & SENSOR_THROUGH_BROKEN)
        return NOTHING;

    bool solid = false;
    fx32 sizeMask = 0;
    if (type & TILE_PARTIAL) {
        if (getSolidQuarter(type, tileX, tileY)) {
            solid = true;
            sizeMask = 0x7000;
        }
    } else {
        sizeMask = 0xF000;
        solid = true;
    }

    // It must have come from above.
    if (type & (TILE_SOLID_ON_TOP | TILE_UNK400) && (type & TILE_SURFACE) != TILE_QUICKSAND) {
        if (lastPosition.y != 0) {
            if (-lastPosition.y > depth)
                solid = false;
        } else if (owner != NULL && -owner->lastPosition.y > depth) {
            solid = false;
        }
    }

    if (solid) {
        if (type & (TILE_SOLID_ON_TOP | TILE_UNK400))
            result |= ON_ONE_WAY;
        else
            flags &= ~SENSOR_RISING;
        if (switchBottomModifierNoStairs(type) && !(flags & SENSOR_DONT_MOVE)) {
            fx32 push = -(sensorY & sizeMask);
            if (positionStep.y != 0) {
                fx32 limit = positionStep.y - FX32(1);
                if (limit > -FX32(2))
                    limit = -FX32(2);
                if (push < limit)
                    push = limit;
                if (push > 0)
                    push = 0;
            }
            linkedPosition->y = -((-positionY & ~0xFFF) + push);
        }
        result |= GROUND_TILE;
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateBottomSensorLine(const LineSensorH& sensor, SensorFlags flags)
{
    fx32 left = MATH_MIN(sensor.left, sensor.right);
    fx32 right = MATH_MAX(sensor.left, sensor.right);
    fx32 y = sensor.y;

    Result result = NOTHING;
    for (fx32 x = left; x < right; x += TILE_SIZE)
        result |= bottomSensorScan(x, y, flags);
    result |= bottomSensorScan(right, y, flags);

    forgetCachedTile();
    if (result & BLOCK_HIT) {
        left -= FX32(1);
        right += FX32(1);
        result &= ~BLOCK_HIT;
    }

    BlockTrigger trigger;
    trigger.tileType = TILE_EMPTY;
    for (fx32 x = left; x < right; x += TILE_SIZE)
        result |= bottomSensorBlockScan(x, sensor.y, flags, &trigger);
    result |= bottomSensorBlockScan(right, sensor.y, flags, &trigger);
    if (trigger.tileType != TILE_EMPTY)
        hitWaitingBlock(trigger, Block::DOWNWARDS);
    return result;
}

CollisionMgr::Result CollisionMgr::updateBottomSensorPoint(const PointSensor& sensor, SensorFlags flags)
{
    Result result = bottomSensorScan(sensor.x, sensor.y, flags) & ~BLOCK_HIT;
    forgetCachedTile();

    BlockTrigger trigger;
    trigger.tileType = TILE_EMPTY;
    result |= bottomSensorBlockScan(sensor.x, sensor.y, flags, &trigger);
    if (trigger.tileType != TILE_EMPTY)
        hitWaitingBlock(trigger, Block::DOWNWARDS);
    return result;
}

CollisionMgr::Result CollisionMgr::updateBottomSensor(bool searchSlopes)
{
    enum { ON_TILE = 1, ON_SLOPE = 2 };     // it goes up: the ground it leaves goes in bottomResult

    Result result = NOTHING;
    u32 leaving = 0;
    lastBottomModifier = bottomModifier;
    bottomModifier = MODIFIER_UNSET;
    bottomModifierFlags = 0;
    damageFlags &= ~DAMAGE_BOTTOM;
    surfaceAngle = 0;
    head[Collider::SIDE_TOP] = NULL;
    bottomTileType = TILE_EMPTY;
    changeFlags &= ~SLOPE_TURNED;

    if (bottomSensor != NULL) {
        SensorFlags flags = bottomSensor->flags;
        if (ignoreBlocks)
            flags &= ~SENSOR_PIPES;

        if (lastBottomModifier != MODIFIER_QUICKSAND) {
            if (bottomResult & GROUND_SLOPE) {
                flags |= SENSOR_ON_SLOPE;
                leaving = ON_SLOPE;
            } else if (linkedVelocity->y > 0 || bottomResult & GROUND_TILE) {
                flags |= SENSOR_RISING;
                leaving = ON_TILE;
            }
            bottomTileY = 0;
        } else if (linkedVelocity->y > 0) {
            flags |= SENSOR_RISING;
            bottomTileY = (TILE_SIZE - linkedPosition->y) & 0xFFFF;
            leaving = ON_TILE;
        }
        if (bottomResult & GROUND_BELOW_SLOPE)
            flags &= ~(SENSOR_RISING | SENSOR_ON_SLOPE);

        result = bottomSensorScanSlope(flags, searchSlopes);
        if (result & (GROUND_SLOPE | GROUND_TILE) && !(result & ON_ONE_WAY))
            leaving = 0;

        if (!(result & (SLOPE_BLOCKED | GROUND_SLOPE | GROUND_TILE))) {
            groundSlopeType = SLOPE_EDGE;
            slopeDirection = SLOPE_NONE;
            leaving &= ~ON_SLOPE;

            if (bottomSensor->flags & SENSOR_LINE)
                result = updateBottomSensorLine(*(const LineSensorH*)bottomSensor, flags);
            else
                result = updateBottomSensorPoint(*(const PointSensor*)bottomSensor, flags);

            if (!(flags & SENSOR_NO_COLLIDERS)) {
                Result found = (this->*bottomSensorSolver)(flags, 0);
                if (found != NOTHING) {
                    result &= ~GROUND_ANY;
                    result |= found;
                }
            }
        }
    }

    if (damageFlags & DAMAGE_SHIELDED)
        damageFlags &= ~(DAMAGE_SHIELDED | DAMAGE_BOTTOM);

    if (!(result & ON_ONE_WAY) && linkedVelocity->y <= 0)
        leaving = 0;
    if (result & GROUND_BELOW_SLOPE) {
        leaving = 0;
        bottomResult |= GROUND_BELOW_SLOPE;
    } else if (bottomResult & GROUND_BELOW_SLOPE) {
        if (!(result & GROUND_ANY))
            bottomResult &= ~GROUND_BELOW_SLOPE;
        leaving = 0;
    }

    const Result bottomBits = SLOPE_BLOCKED | BRICK_HIT | GROUND_ANY;
    result &= ~(ON_ONE_WAY | BLOCK_HIT | GROUND_BELOW_SLOPE);
    collisionResult &= ~bottomBits;
    bottomResult &= ~bottomBits;
    if (leaving) {
        bottomResult |= result;
        result = NOTHING;
    } else {
        collisionResult |= result;
    }

    lastMoveDirection = 0;
    if (linkedVelocity->x < 0)
        lastMoveDirection = 1;
    appliedForce.x = 0;
    appliedForce.y = 0;
    appliedForce.z = 0;
    (this->*bottomSensorModifiers[bottomModifier])();
    return result;
}
