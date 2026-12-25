// ov000
#include "Physics/CollisionMgr.hpp"
#include "Physics/PlatformMgr.hpp"

// What an actor stands on and touches.

enum SlopeSpeed {
    SPEED_RUN,
    SPEED_WALK
};

fx32 CollisionMgr::getSlopeRunSpeed(u32 direction) const
{
    return slopeSpeed[getGroundSlope()][SPEED_RUN][direction];
}

fx32 CollisionMgr::getSlopeWalkSpeed(u32 direction) const
{
    return slopeSpeed[getGroundSlope()][SPEED_WALK][direction];
}

fx32 CollisionMgr::getSlopeBraking(u32 direction) const
{
    return slopeBraking[getGroundSlope()][direction];
}

fx32 CollisionMgr::getSlopeAcceleration(u32 direction) const
{
    return slopeAcceleration[getGroundSlope()][direction];
}

s16 CollisionMgr::getGroundAngle(u8 direction) const
{
    s16 angle = getGroundAngleAbs(0);
    if (direction != 0)
        angle += 0x8000;
    return angle;
}

s16 CollisionMgr::getGroundAngleAbs(u8 direction) const
{
    s16 angle = groundAngles[groundSlopeType][direction];
    if (collisionResult & GROUND_PLATFORM && linkedPlatformMgr != NULL) {
        if (linkedPlatformMgr->getPlatform() != NULL && linkedPlatformMgr->getPlatform()->flags & Platform::LEVEL_GROUND)
            return 0;
        angle = linkedPlatformMgr->angle;
        if (direction != 0)
            angle = -angle;
    }
    return angle;
}

fx32 CollisionMgr::getSlopeDownhillBraking() const
{
    return downhillBraking[getGroundSteepness()];
}

CollisionMgr::SlopeDirection CollisionMgr::getSlopeDirection(bool flipped, SlopeType type) const
{
    s16 angle = groundAngles[type][0];
    if (angle == 0)
        return SLOPE_NONE;
    u8 direction = SLOPE_DESCENDING;
    if (angle > 0)
        direction = SLOPE_ASCENDING;
    if (flipped)
        direction ^= 1;
    return (SlopeDirection)direction;
}

bool CollisionMgr::isGroundUphill(u8 direction) const
{
    u8 uphill = isGroundUphillAbs();
    if (direction != 0)
        uphill ^= 1;
    return uphill;
}

bool CollisionMgr::isGroundUphillAbs() const
{
    return getGroundAngleAbs(0) > 0;
}

// The limits are in the middle between the angles of the slopes that tiles have.
u32 CollisionMgr::getSteepnessLevel(s16 angle)
{
    if (angle < 0)
        angle = -angle;
    if (angle < 0x4FD)
        return STEEPNESS_FLAT;
    if (angle < 0xE72)
        return STEEPNESS_4X1;
    if (angle < 0x1975)
        return STEEPNESS_2X1;
    if (angle < 0x268B)
        return STEEPNESS_1X1;
    return STEEPNESS_1X2;
}

u32 CollisionMgr::getGroundSteepness() const
{
    return getSteepnessLevel(getGroundAngleAbs(0));
}

CollisionMgr::SlopeType CollisionMgr::getGroundSlope() const
{
    if (collisionResult & GROUND_PLATFORM && linkedPlatformMgr != NULL) {
        s16 angle = linkedPlatformMgr->angle;
        s16 steepness = angle < 0 ? -angle : angle;
        if (steepness < 0x975)
            return SLOPE_EDGE;
        if (steepness < 0x1975)
            return angle > 0 ? SLOPE_UP_2X1_PART1 : SLOPE_DOWN_2X1_PART1;
        if (steepness < 0x268B)
            return angle > 0 ? SLOPE_UP_1X1 : SLOPE_DOWN_1X1;
        return angle > 0 ? SLOPE_UP_1X2_PART1 : SLOPE_DOWN_1X2_PART1;
    }
    return (SlopeType)groundSlopeType;
}

TileType CollisionMgr::getSideModifierType(u8 direction) const
{
    return (TileType)(sideModifierFlags[direction] & TILE_SURFACE);
}

TileType CollisionMgr::getTopModifierType() const
{
    return (TileType)(topModifierFlags & TILE_SURFACE);
}

TileType CollisionMgr::getBottomModifierType() const
{
    return (TileType)(bottomModifierFlags & TILE_SURFACE);
}

void CollisionMgr::setAttachedTileAbs(u16 x, u16 y)
{
    attachedTileX = TILE_CORNER(x);
    attachedTileY = TILE_CORNER(y);
}

void CollisionMgr::setAttachedTile(fx32 x, fx32 y)
{
    attachedTileX = TILE_PIXEL(x & ~0xFFFF);
    attachedTileY = TILE_PIXEL(-y & ~0xFFFF);
}
