// ov000
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Player/Player.hpp"

// Doors and pipes that a player stands at.

const u32 CollisionMgr::doorTypes[6] = { DOOR_NORMAL, DOOR_NORMAL, DOOR_MINI, DOOR_BOSS, DOOR_BOSS, DOOR_BOSS };

const fx32 CollisionMgr::doorOffsetX[6] = { FX32(16), 0, FX32(8), FX32(24), FX32(8), -FX32(8) };

inline bool CollisionMgr::isMiniPlayer() const
{
    return playerID >= 0 && Game::getPlayer(playerID)->isMini();
}

static inline TileType getPipeType(u16 x, u16 y)
{
    return CollisionMgr::getTileTypeAbs(x, y) & ~TILE_PIPE_COLOR;
}

u32 CollisionMgr::accessDoor(Vec3& position) const
{
    fx32 x = linkedPosition->x;
    fx32 y = linkedPosition->y;
    fx32 z = linkedPosition->z;
    fx32 feet = ((const LineSensorH*)bottomSensor)->y;
    TileType type = getTileTypeAbs(TILE_PIXEL(x), TILE_PIXEL(-(y + feet + FX32(1))));
    if (!(type & TILE_ENTRANCE) || type & TILE_SOLID)
        return DOOR_NONE;
    if (type == TILE_DOOR_MINI && !isMiniPlayer())
        return DOOR_NONE;

    position.x = x & ~0xFFFF;
    position.y = y;
    position.z = z;
    position.x += doorOffsetX[type & TILE_ID];
    if (Entrance::tryUseEntrance(position.x, position.y + FX32(1), playerID) == USE_NOTHING)
        return DOOR_NONE;
    Entrance::setSpawnEntrance(Entrance::targetEntranceID, playerID);
    return doorTypes[type & TILE_ID];
}

// direction: the way the player walks into it, 0 to the right.
u32 CollisionMgr::accessPipeSides(Vec3& position, s32 direction) const
{
    const LineSensorV& sensor = *(const LineSensorV*)sideSensor;
    fx32 low = MATH_MIN(sensor.top, sensor.bottom);
    fx32 high = MATH_MAX(sensor.top, sensor.bottom);
    fx32 offsetX = sensor.x + FX32(1);
    fx32 y = linkedPosition->y;
    fx32 z = linkedPosition->z;

    TileType mouthTop = TILE_PIPE_LEFT_TOP;
    TileType mouthBottom = TILE_PIPE_LEFT_BOTTOM;
    TileType miniMouth = TILE_PIPE_MINI_LEFT;
    if (direction != 0) {
        mouthTop = TILE_PIPE_RIGHT_TOP;
        mouthBottom = TILE_PIPE_RIGHT_BOTTOM;
        miniMouth = TILE_PIPE_MINI_RIGHT;
        offsetX = MIRROR_X(offsetX);
    }
    fx32 x = linkedPosition->x + offsetX;

    TileType type = getPipeType(TILE_PIXEL(x), TILE_PIXEL_UP(low + y));
    if (type == miniMouth) {
        if (!isMiniPlayer())
            return 0;
    } else if (type != mouthBottom) {
        return 0;
    }

    type = getPipeType(TILE_PIXEL(x), TILE_PIXEL_UP(y + high));
    if (type == miniMouth) {
        if (!isMiniPlayer())
            return 0;
    } else if (type != mouthTop && type != mouthBottom) {
        return 0;
    }

    position.x = x & ~0xFFFF;
    position.y = y;
    position.z = z;
    u32 use = Entrance::tryUseEntrance(position.x, position.y + FX32(1), playerID);
    if (use != USE_NOTHING) {
        if (use == USE_REGULAR)
            Entrance::setSpawnEntrance(Entrance::targetEntranceID, playerID);
        if (type == miniMouth) {
            use |= USE_MINI_PIPE;
            position.x += FX32(8);
        } else if (direction == 0) {
            position.x += FX32(16);
        }
    }
    return use;
}

// Nobody fits in a pipe who is wider than its two tiles; the whole sensor has to be below its mouth.
u32 CollisionMgr::accessPipeDown(Vec3& position) const
{
    const LineSensorH& sensor = *(const LineSensorH*)topSensor;
    fx32 left = MATH_MIN(sensor.left, sensor.right);
    fx32 right = MATH_MAX(sensor.left, sensor.right);
    if (right - left > FX32(31))
        return 0;

    fx32 x = linkedPosition->x;
    fx32 z = linkedPosition->z;
    u16 tileX = TILE_PIXEL(x + left);
    u16 tileY = TILE_PIXEL(-(linkedPosition->y + sensor.y + FX32(1)));
    s32 width = 16;
    TileType type = getPipeType(tileX, tileY);
    if (type == TILE_PIPE_BOTTOM_LEFT) {
        width = 32;
    } else if (type == TILE_PIPE_MINI_BOTTOM) {
        if (!isMiniPlayer())
            return 0;
    } else if (type != TILE_PIPE_BOTTOM_RIGHT) {
        return 0;
    }

    u32 use = 0;
    u16 end = TILE_CORNER(tileX) + width;
    if (TILE_PIXEL(x + right) < end) {
        position.x = ((s16)end - (type == TILE_PIPE_MINI_BOTTOM ? 8 : 16)) << 12;
        position.y = -TILE_CORNER(tileY) << 12;
        position.z = z;
        use = Entrance::tryUseEntrance(position.x, position.y, playerID);
        if (use != USE_NOTHING) {
            if (use == USE_REGULAR)
                Entrance::setSpawnEntrance(Entrance::targetEntranceID, playerID);
            position.y -= FX32(16);
            if (type == TILE_PIPE_MINI_BOTTOM)
                use |= USE_MINI_PIPE;
        }
    }
    return use;
}

u32 CollisionMgr::accessPipeUp(Vec3* position) const
{
    const LineSensorH& sensor = *(const LineSensorH*)bottomSensor;
    fx32 left = MATH_MIN(sensor.left, sensor.right);
    fx32 right = MATH_MAX(sensor.left, sensor.right);
    if (right - left > FX32(31))
        return 0;

    fx32 x = linkedPosition->x;
    fx32 y = linkedPosition->y;
    fx32 z = linkedPosition->z;
    u16 tileX = TILE_PIXEL(x + left);
    s32 width = 16;
    TileType type = getPipeType(tileX, TILE_PIXEL(-y));
    if (type == TILE_PIPE_TOP_LEFT) {
        width = 32;
    } else if (type == TILE_PIPE_MINI_TOP) {
        if (!isMiniPlayer())
            return 0;
    } else if (type != TILE_PIPE_TOP_RIGHT) {
        return 0;
    }
    if (position == NULL)
        return 1;

    u32 use = 0;
    u16 end = TILE_CORNER(tileX) + width;
    if (TILE_PIXEL(x + right) < end) {
        position->x = ((s16)end - (type == TILE_PIPE_MINI_TOP ? 8 : 16)) << 12;
        position->y = y;
        position->z = z;
        use = Entrance::tryUseEntrance(position->x, position->y, playerID);
        if (use != USE_NOTHING) {
            if (use == USE_REGULAR) {
                Entrance::setSpawnEntrance(Entrance::targetEntranceID, playerID);
                position->y -= type == TILE_PIPE_MINI_TOP ? FX32(16) : FX32(32);
            }
            if (type == TILE_PIPE_MINI_TOP)
                use |= USE_MINI_PIPE;
        }
    }
    return use;
}
