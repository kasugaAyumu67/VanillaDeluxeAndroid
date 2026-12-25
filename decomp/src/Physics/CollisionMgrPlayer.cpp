// ov000
#include "Physics/TileSensor.hpp"
#include "Game/Stage.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"

// Everything a frame needs in one call: for things without an entity, and for the player, whose vertical sensor looks to
// both sides and who can be squeezed between two walls.

CollisionMgr::Result CollisionMgr::updateCombined(Vec3* position, Vec3* velocity, s8* playerID, const Sensor* bottomSensor,
                                                  const Sensor* topSensor, const Sensor* sideSensor,
                                                  PlatformMgr* platformMgr, u8 platformGroupID)
{
    linkedPlatformMgr = platformMgr;
    platformMgr->init(position, platformGroupID);
    platformMgr->linkedCollisionMgr = this;
    init(position, velocity, playerID, bottomSensor, topSensor, sideSensor, NULL);

    damageTileType = DAMAGE_TILE_NONE;
    updateGround();
    updateTopSensor(NOTHING);
    updateSideSensors(NULL, SENSOR_POINT);
    return collisionResult;
}

CollisionMgr::Result CollisionMgr::updateWallCollision(fx32* velocityX, SensorFlags flags)
{
    Result result = updateSideSensors(velocityX, flags);
    lastPosition.x = linkedPosition->x;
    return result;
}

inline CollisionMgr::Result CollisionMgr::updateGround()
{
    Result result = updateBottomSensor(false);
    if (linkedPlatformMgr != NULL && linkedPlatformMgr->update(result, 0, false)) {
        result |= GROUND_PLATFORM;
        collisionResult |= GROUND_PLATFORM;
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateGroundCollision()
{
    damageTileType = DAMAGE_TILE_NONE;
    return updateGround();
}

inline CollisionMgr::Result CollisionMgr::scanClimbable(fx32 x, fx32 y, Result corner)
{
    u32 type = getTileTypeAbs(TILE_PIXEL(x), TILE_PIXEL_UP(y));
    if (!(type & TILE_CLIMBABLE))
        return NOTHING;
    if (type >= (TILE_CLIMBABLE | 2))
        climbableType = CLIMBABLE_FENCE;
    return corner;
}

CollisionMgr::Result CollisionMgr::scanPlayerClimbable(fx32 top, fx32 bottom, fx32 right, fx32 left)
{
    Result result = scanClimbable(right, top, CLIMB_TOP_RIGHT);
    result |= scanClimbable(right, bottom, CLIMB_BOTTOM_RIGHT);
    result |= scanClimbable(left, top, CLIMB_TOP_LEFT);
    result |= scanClimbable(left, bottom, CLIMB_BOTTOM_LEFT);
    return result;
}

CollisionMgr::Result CollisionMgr::updatePlayer(Player& player)
{
    damageTileType = DAMAGE_TILE_NONE;
    damageFlags = DAMAGE_NONE;
    playerFlags &= ~HIT_PIPE;
    if (Game::actorTimer - lastPlayerUpdate > 1) {
        lastPosition.x = player.lastPosition.x;
        lastPosition.y = player.lastPosition.y;
    }
    positionStep.x = linkedPosition->x - lastPosition.x;
    positionStep.y = linkedPosition->y - lastPosition.y;
    if (positionStep.y > 0) {
        if (positionStep.y < FX32(1))
            positionStep.y = FX32(1);
    } else {
        if (positionStep.y > -FX32(1))
            positionStep.y = -FX32(1);
    }
    surfaceAngle = 0;

    Result result = updatePlayerHorizontal(player);
    Result before = collisionResult;
    result |= updatePlayerVertical(player);
    if (before & (WALL_CLIP_RIGHT | WALL_CLIP_LEFT) && linkedPlatformMgr != NULL) {
        // Walls had moved it, perhaps off its platform.
        u32 flags = 0;
        if (linkedVelocity->y > 0)
            flags |= PlatformMgr::RISING;
        if (!linkedPlatformMgr->updateCurrent(result & GROUND_ANY, flags, false))
            collisionResult &= ~GROUND_PLATFORM;
    }

    climbableType = CLIMBABLE_VINE;
    fx32 sensorTop = MATH_MAX(climbSensor->top, climbSensor->bottom);
    fx32 sensorX = climbSensor->x;
    fx32 x = linkedPosition->x;
    fx32 y = linkedPosition->y;
    fx32 top = y + sensorTop;
    Result climbable = scanPlayerClimbable(top, y + FX32(1), x + sensorX, x - (sensorX + FX32(1)));
    if (playerFlags & SNAP_TO_CLIMB_TOP && climbable != NOTHING && linkedVelocity->y > 0 && !(climbable & CLIMB_TOP)) {
        linkedPosition->y = -(((FX32(15) - top) & ~0xFFFF) + sensorTop);
        climbable |= CLIMB_TOP;
    }

    collisionResult &= ~CLIMB_ANY;
    collisionResult |= climbable;
    lastPosition.x = linkedPosition->x;
    lastPosition.y = linkedPosition->y;
    setPlayerUpdate();
    return result | climbable;
}

enum WallSides {
    TOUCHES_RIGHT = 1,
    TOUCHES_LEFT = 2,
    TOUCHES_BOTH = TOUCHES_RIGHT | TOUCHES_LEFT,
    COVERED_RIGHT = 0x10,           // along the whole line
    COVERED_LEFT = 0x20
};

static inline u32 scanSolidLine(fx32 x, fx32 bottom, fx32 top, u32 touches, u32 covered)
{
    u32 sides = 0;
    s32 count = 0;
    s32 solid = 0;
    for (fx32 y = bottom; y < top; y += TILE_SIZE) {
        if (CollisionMgr::scanSolidTile(x, y)) {
            sides |= touches;
            solid++;
        }
        count++;
    }
    if (CollisionMgr::scanSolidTile(x, top)) {
        sides |= touches;
        solid++;
    }
    count++;
    if (count == solid)
        sides |= covered;
    return sides;
}

CollisionMgr::Result CollisionMgr::updatePlayerVertical(Player& player)
{
    const LineSensorV& sensor = *(const LineSensorV*)sideSensor;
    lastSideModifier[0] = sideModifier[0];
    lastSideModifier[1] = sideModifier[1];
    sideModifier[0] = MODIFIER_UNSET;
    sideModifier[1] = MODIFIER_UNSET;
    sideModifierFlags[0] = 0;
    sideModifierFlags[1] = 0;

    SensorFlags flags = sensor.flags;
    if (ignoreBlocks)
        flags &= ~SENSOR_PIPES;
    fx32 bottom = MATH_MIN(sensor.top, sensor.bottom);
    fx32 top = MATH_MAX(sensor.top, sensor.bottom);

    // Is it between two walls? Mini Mario is only when they cover all of it.
    fx32 lineBottom = linkedPosition->y + bottom;
    fx32 lineTop = linkedPosition->y + top;
    u32 sides = scanSolidLine(linkedPosition->x + sensor.x - FX32(1), lineBottom, lineTop, TOUCHES_RIGHT, COVERED_RIGHT);
    sides |= scanSolidLine(linkedPosition->x - sensor.x, lineBottom, lineTop, TOUCHES_LEFT, COVERED_LEFT);
    if (player.isMini())
        sides = (sides & (COVERED_RIGHT | COVERED_LEFT)) >> 4;
    u32 touches = sides & TOUCHES_BOTH;
    if (touches == TOUCHES_BOTH || collisionResult & SQUEEZED) {
        if (!player.isMega() && !(player.transitionFlag & PlayerBase::TRANSITION_MEGA_SHRINK)) {
            // Don't let the walls move it back and forth: it goes out to the right.
            flags |= SENSOR_ONLY_LOOK;
            player.position.x += FX32(1);
        }
    }

    // First the side it moves to.
    fx32 x = sensor.x;
    u8 direction = 0;
    u8 moveDirection = 0;
    u8 damage = DAMAGE_RIGHT;
    if (positionStep.x < 0) {
        moveDirection = 1;
        x = MIRROR_X(x);
        direction = 1;
        damage = DAMAGE_LEFT;
    } else if (positionStep.x == 0) {
        moveDirection = 2;
    }
    Result front = scanWall(x, top, bottom, flags, direction, moveDirection);
    if (front & BRICK_HIT)
        front = (front & ~BRICK_HIT) | BLOCK_DESTROYED;
    Result found = (this->*sideSensorSolver)(flags, direction, 0);
    if (found != NOTHING)
        front = found;
    if (damageFlags & DAMAGE_SHIELDED)
        damageFlags &= ~(damage | DAMAGE_SHIELDED);
    if (damageFlags & damage)
        front = NOTHING;
    if (front != NOTHING)
        flags |= SENSOR_ONLY_LOOK;

    // Then the other side. When it stands still that becomes direction 3: the same as 1 for most of what is done with it,
    // but the full wall and the modifier end up where they don't belong.
    u8 other = moveDirection ^ 1;
    x = MIRROR_X(x);
    Result back = scanWall(x, top, bottom, flags, other, moveDirection);
    found = (this->*sideSensorSolver)(flags, other, 0);
    if (found != NOTHING)
        back = found;
    damage ^= DAMAGE_LEFT | DAMAGE_RIGHT;
    if (damageFlags & DAMAGE_SHIELDED)
        damageFlags &= ~(damage | DAMAGE_SHIELDED);
    if (damageFlags & damage)
        back = NOTHING;

    if (touches == TOUCHES_BOTH && !player.isMega() && !(player.transitionFlag & PlayerBase::TRANSITION_MEGA_SHRINK))
        collisionResult |= SQUEEZED;
    else if (sides == 0)
        collisionResult &= ~SQUEEZED;

    Result result = (front | back) & ~BLOCK_HIT;
    collisionResult &= ~(BLOCK_DESTROYED | PIPE_DESTROYED | WALL_ANY);
    collisionResult |= result;
    return result;
}

CollisionMgr::Result CollisionMgr::updatePlayerHorizontal(Player& player)
{
    bool mega = player.isMega();
    Result tiles = updateBottomSensor(mega);
    Collider* ground = head[Collider::SIDE_TOP];
    Result result = tiles;
    if (ground != NULL && player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
        ground->updateFlag |= Collider::GROUND_POUNDED;

    if (linkedPlatformMgr != NULL) {
        u32 flags = linkedPlatformMgr->flags;
        if (linkedVelocity->y > 0)
            flags |= PlatformMgr::RISING;
        if (linkedPlatformMgr->update(tiles, flags, mega) && !(flags & PlatformMgr::RISING)) {
            collisionResult |= GROUND_PLATFORM;
            result |= GROUND_PLATFORM;
            if (linkedPlatformMgr->platformType == PLATFORM_DEFORMING) {
                result |= ON_TIGHTROPE | GROUND_DEFORMING;
                collisionResult |= ON_TIGHTROPE | GROUND_DEFORMING;
            }
            if (getGroundSteepness() != STEEPNESS_FLAT) {
                result |= GROUND_SLOPE;
                collisionResult |= GROUND_SLOPE;
            }

            Platform* platform = linkedPlatformMgr->getPlatform();
            if (platform != NULL) {
                if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
                    platform->status |= Platform::GROUND_POUNDED;
                if (platform->modifier != TILE_MODIFIER_NONE)
                    switchBottomModifier((TileType)(platform->modifier << 12));
                if (platform->flags & Platform::ONLY_PLAYERS) {     // it takes them along, but they don't stand on it
                    result &= ~(GROUND_PLATFORM | GROUND_SLOPE);
                    collisionResult &= ~(GROUND_PLATFORM | GROUND_SLOPE);
                }
            }
        }
    }

    if (!(collisionResult & GROUND_ANY)) {
        const LineSensorH& sensor = *(const LineSensorH*)bottomSensor;
        fx32 left = MATH_MIN(sensor.left, sensor.right);
        fx32 right = MATH_MAX(sensor.left, sensor.right);
        fx32 y = sensor.y;
        result |= ON_POLE;
        for (fx32 x = left; x < right; x += TILE_SIZE) {
            if (getTileTypeAbs(TILE_PIXEL(linkedPosition->x + x), TILE_PIXEL(-(linkedPosition->y + y))) != TILE_POLE)
                result &= ~ON_POLE;
        }
        if (getTileTypeAbs(TILE_PIXEL(linkedPosition->x + right), TILE_PIXEL(-(linkedPosition->y + y))) != TILE_POLE)
            result &= ~ON_POLE;
    }

    Result bottom = result & ~GROUND_PLATFORM;
    if (player.isMini())
        bottom &= ~GROUND_COLLIDER;
    return result | updateTopSensor(bottom);
}

CollisionMgr::Result CollisionMgr::updatePlayerGroundCollision()
{
    damageTileType = DAMAGE_TILE_NONE;
    positionStep.x = 0;
    positionStep.y = 0;
    return updateGround();
}

TileType CollisionMgr::getTileTypeAbs(u16 x, u16 y)
{
    return (TileType)Stage::stageLayout->getTileBehavior(x & Game::wrapX >> 12, y, Game::localPlayerID);
}

bool CollisionMgr::cacheTilePosition(u16 x, u16 y)
{
    u16 tileX = TILE_CORNER(x);
    u16 tileY = TILE_CORNER(y);
    if (cachedTileX == tileX && cachedTileY == tileY)
        return false;
    cachedTileX = tileX;
    cachedTileY = tileY;
    return true;
}
