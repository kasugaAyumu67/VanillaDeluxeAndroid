#include "Game/Stage.hpp"
#include "Game/StageActor.hpp"
#include "Math/Math.hpp"
#include "Physics/TileSensor.hpp"

// Walls. Like the ground it runs from fast memory: every actor does it in every frame.

void CollisionMgr::switchSideModifier(TileType type, u8 direction)
{
    u32 flags = type & (TILE_SURFACE | TILE_ID);
    u8 modifier = tileModifiers[TILE_MODIFIER(flags)];
    if (sideModifier[direction] > modifier) {
        sideModifier[direction] = modifier;
        sideModifierFlags[direction] = flags;
    }
}

// How far a sensor in a wall has to go back: to the edge of the solid part (size 1/2 or 1 tile, as a mask), but not much
// faster than it came in.
static inline fx32 getWallPush(fx32 sensorX, fx32 sizeMask, fx32 stepX, u8 direction)
{
    fx32 push;
    if (direction != 0) {
        push = sizeMask - (sensorX & sizeMask);
        if (stepX != 0) {
            fx32 limit = -stepX;
            if (limit < FX32(2))
                limit = FX32(2);
            if (push > limit)
                push = limit;
        }
    } else {
        push = -(sensorX & sizeMask);
        if (stepX != 0) {
            fx32 limit = -stepX;
            if (limit > -FX32(2))
                limit = -FX32(2);
            if (push < limit)
                push = limit;
        }
    }
    return push;
}

// Spikes at the side of a tile harm only who moves against them.
static inline bool isHarmedBySide(TileType type, u8 direction, u8 moveDirection, fx32 stepX)
{
    if (!(type & TILE_HARMFUL))
        return false;
    if (type & TILE_HARMFUL_ALL_AROUND)
        return true;
    if (direction != moveDirection || (type & TILE_SPIKE_DIRECTION) != moveDirection)
        return false;
    return (direction == 0 && stepX > 0) || (direction == 1 && stepX < 0);
}

CollisionMgr::Result CollisionMgr::sideSensorScan(fx32 x, fx32 y, SensorFlags flags, u8 direction, u8 moveDirection)
{
    fx32 positionX = linkedPosition->x;
    fx32 sensorX = positionX + x;
    u16 tileX = TILE_PIXEL(sensorX);
    u16 tileY = TILE_PIXEL(-(linkedPosition->y + y));
    fx32 left = getTileLeft(tileX);
    fx32 top = getTileTop(tileY);
    Result result = NOTHING;

    TileType type = getTileTypeAbs(tileX, tileY);
    TileType wall = TILE_ANY_SOLID;
    if (collisionResult & GROUND_SLOPE)
        wall &= ~TILE_SLOPE_FILLING;
    type = applyIgnoreBlocks(type);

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
    if (flags & SENSOR_DESTROY_BLOCKS && type & TILE_ANY_BLOCK && !(type & TILE_INVISIBLE_BLOCK)) {
        destroyBlock(left, top, type, direction, flags, center);
        return BRICK_HIT;
    }

    if (type & TILE_QUESTION_BLOCK) {
        if ((u32)type >= TILE_INVISIBLE_BLOCK_30)
            return NOTHING;
        if (flags & SENSOR_QUESTION_BLOCKS) {
            hitBlock(left, top, type & TILE_ID, Block::QUESTION, direction, false);
            result |= BLOCK_HIT;
        }
    }

    if (type & wall) {
        if (isBrickHit(type, flags)) {
            if (hitBlock(left, top, type & TILE_ID, Block::BRICK, direction, false))
                result |= BLOCK_HIT;
            if (flags & SENSOR_BREAK_SOUND)
                SND::playSFX(SFX_BREAK_BLOCK, &center);
            if (flags & SENSOR_THROUGH_BROKEN)
                return NOTHING;
            if (type & TILE_EMPTY_BRICK && flags & SENSOR_BREAK_EMPTY_BRICKS)
                return NOTHING;
        } else if (type & TILE_ENTRANCE && flags & SENSOR_PIPES && !(playerFlags & HIT_PIPE)) {
            s32 left = Pipe::hit(type, tileX, tileY, linkedVelocity->x < 0 ? Block::LEFTWARDS : Block::RIGHTWARDS, playerID);
            if (left >= 0) {
                playerFlags |= HIT_PIPE;
                if (left == 0)
                    return PIPE_DESTROYED;
            }
        }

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

        if (solid) {
            fx32 push = getWallPush(sensorX, sizeMask, positionStep.x, direction);
            fx32 newX = (positionX & ~0xFFF) + push;
            if (direction == 0)
                newX += 0xFFF;
            if (push != 0) {
                if (!(flags & SENSOR_DONT_MOVE))
                    linkedPosition->x = newX;
                result |= direction != 0 ? WALL_CLIP_LEFT : WALL_CLIP_RIGHT;
            }
            result |= direction != 0 ? WALL_LEFT : WALL_RIGHT;
            switchSideModifier(type, direction);
        }
    }

    if (isHarmedBySide(type, direction, moveDirection, positionStep.x))
        touchHarmfulTile(type, moveDirection != 0 ? DAMAGE_LEFT : DAMAGE_RIGHT);
    else if (type & TILE_ANY_SOLID)
        damageFlags |= DAMAGE_SHIELDED;
    return result;
}

CollisionMgr::Result CollisionMgr::updateSideSensorLine(const LineSensorV& sensor, u8 direction, SensorFlags flags)
{
    fx32 x = direction == 1 ? MIRROR_X(sensor.x) : sensor.x;
    return scanWall(x, sensor.top, sensor.bottom, flags, direction, direction);
}

CollisionMgr::Result CollisionMgr::updateSideSensorPoint(const PointSensor& sensor, u8 direction, SensorFlags flags)
{
    fx32 x = direction == 1 ? MIRROR_X(sensor.x) : sensor.x;
    Result result = sideSensorScan(x, sensor.y, flags, direction, direction);
    if (result & (WALL_RIGHT | WALL_LEFT))
        result |= getFullWall(direction);
    return result;
}

CollisionMgr::Result CollisionMgr::updateSideSensors(fx32* velocityX, SensorFlags flags)
{
    Result result = NOTHING;
    damageFlags &= ~(DAMAGE_LEFT | DAMAGE_RIGHT);
    playerFlags &= ~HIT_PIPE;
    head[Collider::SIDE_SIDES] = NULL;

    u8 direction = (velocityX != NULL ? *velocityX : linkedVelocity->x) < 0;

    if (sideSensor != NULL) {
        SensorFlags sensorFlags = sideSensor->flags | flags;
        if (ignoreBlocks)
            sensorFlags &= ~SENSOR_PIPES;
        lastSideModifier[direction] = sideModifier[direction];
        sideModifier[direction] = MODIFIER_UNSET;
        sideModifierFlags[direction] = 0;

        if (sensorFlags & SENSOR_LINE)
            result = updateSideSensorLine(*(const LineSensorV*)sideSensor, direction, sensorFlags);
        else
            result = updateSideSensorPoint(*(const PointSensor*)sideSensor, direction, sensorFlags);

        if (!(sensorFlags & SENSOR_NO_COLLIDERS)) {
            Result found = (this->*sideSensorSolver)(sensorFlags, direction, 0);
            if (found != NOTHING) {
                result &= ~getWallMask(direction);
                result |= found;
            }
        }
    }

    if (damageFlags & DAMAGE_SHIELDED)
        damageFlags &= ~(DAMAGE_SHIELDED | DAMAGE_LEFT | DAMAGE_RIGHT);

    result &= ~BLOCK_HIT;
    collisionResult &= ~getWallMask(direction);
    collisionResult |= result;
    return result;
}
