#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageActor.hpp"
#include "Math/Math.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Physics/PlatformMgr.hpp"

#define CATCH_ABOVE FX32(1)             // how far above and below the surface something still gets on it
#define CATCH_BELOW FX32(8)
#define CATCH_BELOW_DEEP FX32(16)
#define WIDE_REACH FX32(8)
#define ROPE_END FX32(8)                // nobody comes closer to the ends of one that bends

Platform* PlatformMgr::lastPlatform;
fx32 PlatformMgr::highestSurface;
PlatformMgr::CheckFunction PlatformMgr::checkFunction;

PlatformMgr::CheckFunction PlatformMgr::checkFunctions[3] = {
    &PlatformMgr::check,
    &PlatformMgr::checkWrap,
    &PlatformMgr::checkWrap
};

PlatformMgr::TypeFunction PlatformMgr::typeFunctions[PLATFORM_TYPE_COUNT][2] = {
    { &PlatformMgr::checkByHeight, &PlatformMgr::checkByHeight },
    { &PlatformMgr::checkByDistance, &PlatformMgr::checkByHeight },
    { &PlatformMgr::checkByHeight, &PlatformMgr::checkByHeight },
    { &PlatformMgr::checkByDistance, &PlatformMgr::checkByHeight },
    { &PlatformMgr::checkDeforming, &PlatformMgr::checkDeforming },
    { &PlatformMgr::checkRound, &PlatformMgr::checkRound },
    { &PlatformMgr::checkRoundInside, &PlatformMgr::checkRoundInside },
    { &PlatformMgr::checkFlat, NULL }
};

// Some are only for players.
static inline bool isRefused(const PlatformMgr& self, u16 platformFlags)
{
    return (platformFlags & Platform::ONLY_PLAYERS) != 0 && self.owner->actorType != ACTOR_PLAYER;
}

static inline bool canStandOn(const PlatformMgr& self, const Platform& platform)
{
    return isSameLayer(self.groupID, platform.layerID) && self.owner != platform.owner;
}

// y may be the distance from the surface, for a surface at 0.
static inline bool isAtSurface(fx32 y, fx32 surface, fx32 depth, u32 onGround)
{
    return y <= surface + CATCH_ABOVE && y >= surface - depth && !(onGround != 0 && y >= surface);
}

static inline bool isBelowSurface(fx32 y, fx32 surface, u32 onGround)
{
    return y <= surface + CATCH_ABOVE && !(onGround != 0 && y >= surface);
}

// The other leg of a triangle.
static inline fx32 getLeg(fx32 hypotenuse, fx32 leg)
{
    return Math::sqrt64((s64)hypotenuse * hypotenuse - (s64)leg * leg);
}

u16 PlatformMgr::getPlatformFlags(u32 mask)
{
    return head != NULL ? head->flags & mask : 0;
}

bool PlatformMgr::isNearLedge(fx32 distance, s32 leftwards)
{
    if (head == NULL)
        return false;
    fx32 rest = leftwards != 0 ? this->distance : head->length - this->distance;
    u16 ledge = leftwards != 0 ? Platform::LEDGE_LEFT : Platform::LEDGE_RIGHT;
    return (head->flags & ledge) == 0 && rest <= distance;
}

bool PlatformMgr::checkFlat(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide)
{
    Vec3 sensor;
    if (linkedCollisionMgr == NULL || !linkedCollisionMgr->getBottomSensorSize(sensor))
        return false;

    fx32 x = linkedPosition->x & Game::wrapX;
    fx32 y = linkedPosition->y;
    fx32 left = wrapOffset + platform.pointStart.x;
    fx32 right = wrapOffset + platform.pointEnd.x;
    if (!canStandOn(*this, platform) || x + sensor.y <= left || x + sensor.x >= right)
        return false;

    fx32 surface = platform.pointStart.y - sensor.z;
    if (!isAtSurface(y, surface, CATCH_BELOW, onGround))
        return false;
    linkedPosition->y = surface;
    angle = 0;
    distance = x - left;
    return true;
}

bool PlatformMgr::checkRoundInside(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide)
{
    const RoundPlatform& round = static_cast<const RoundPlatform&>(platform);
    Vec3& position = *linkedPosition;
    u16 platformFlags = round.flags;
    if (isRefused(*this, platformFlags) || !canStandOn(*this, round))
        return false;

    Vec2 offset(position.x - round.middle.x, position.y - round.middle.y);
    fx32 radius = round.radius;
    fx32 fromMiddle = offset.length();
    if ((platformFlags & Platform::CATCH_FROM_BELOW) != 0) {
        if (fromMiddle >= radius) {
            fx32 y = -getLeg(radius, offset.x);
            if (position.y <= y + round.middle.y && highestSurface < y + round.middle.y) {
                roundOffset.x = offset.x;
                roundOffset.y = y;
                position.y = y + round.middle.y;
                highestSurface = position.y;
                setAngle(Math::atan2(y, offset.x) + 0x4000, platformFlags);
            }
        }
        return false;               // it is on it all the same, but nobody knows
    }

    if (fromMiddle < radius - CATCH_ABOVE || fromMiddle >= radius + CATCH_BELOW)
        return false;
    s16 direction = Math::atan2(offset.y, offset.x);
    if (direction >= 0 || (u16)(direction - (round.angle - round.arcRight)) >= round.arcLength)
        return false;

    if (&platform == lastPlatform && direction <= -0x1000 && direction >= -0x7000) {
        // It walks on: x stays.
        fx32 y = -getLeg(radius, offset.x);
        if (highestSurface >= y + round.middle.y)
            return false;
        roundOffset.x = offset.x;
        roundOffset.y = y;
        position.y = y + round.middle.y;
        highestSurface = position.y;
        setAngle(Math::atan2(y, offset.x) + 0x4000, platformFlags);
    } else {
        fx32 x = FX_Mul(radius, FX_Cos(direction));
        fx32 y = FX_Mul(radius, FX_Sin(direction));
        if (highestSurface >= y + round.middle.y)
            return false;
        roundOffset.x = x;
        roundOffset.y = y;
        position.x = x + round.middle.x;
        position.y = y + round.middle.y;
        highestSurface = position.y;
        setAngle(direction + 0x4000, platformFlags);
    }
    return true;
}

bool PlatformMgr::checkRound(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide)
{
    const RoundPlatform& round = static_cast<const RoundPlatform&>(platform);
    Vec3& position = *linkedPosition;
    u16 platformFlags = round.flags;
    if (isRefused(*this, platformFlags) || !canStandOn(*this, round))
        return false;

    Vec2 offset(position.x - round.middle.x, position.y - round.middle.y);
    fx32 radius = round.radius;
    fx32 fromMiddle = offset.length();
    if ((platformFlags & Platform::CATCH_FROM_BELOW) != 0) {
        if (fromMiddle > radius || offset.y < 0)
            return false;
        fx32 y = getLeg(radius, offset.x);
        if (position.y > y + round.middle.y || highestSurface >= y + round.middle.y)
            return false;
        roundOffset.x = offset.x;
        roundOffset.y = y;
        position.y = y + round.middle.y;
        highestSurface = position.y;
        setAngle(Math::atan2(y, offset.x) - 0x4000, platformFlags);
        return true;
    }

    if (fromMiddle > radius + CATCH_ABOVE || fromMiddle <= radius - CATCH_BELOW)
        return false;
    s16 direction = Math::atan2(offset.y, offset.x);
    if (direction < 0 || (u16)(direction - (round.angle - round.arcRight)) >= round.arcLength)
        return false;

    if (&platform == lastPlatform) {
        fx32 y = getLeg(radius, offset.x);
        if (highestSurface >= y + round.middle.y)
            return false;
        roundOffset.x = offset.x;
        roundOffset.y = y;
        position.y = y + round.middle.y;
        highestSurface = position.y;
        setAngle(Math::atan2(y, offset.x) - 0x4000, platformFlags);
    } else {
        fx32 x = FX_Mul(radius, FX_Cos(direction));
        fx32 y = FX_Mul(radius, FX_Sin(direction));
        if (highestSurface >= y + round.middle.y)
            return false;
        roundOffset.x = x;
        roundOffset.y = y;
        position.x = x + round.middle.x;
        position.y = y + round.middle.y;
        highestSurface = position.y;
        setAngle(direction - 0x4000, platformFlags);
    }
    return true;
}

// The height of the line from one point to another at x.
static inline fx32 getHeightAt(fx32 x, const Vec2& from, const Vec2& to)
{
    Vec2 offset;
    Vec2 step(to.x - from.x, to.y - from.y);
    offset.x = x - from.x;
    offset.y = FX_Div(FX_Mul(offset.x, step.y), step.x);
    return offset.y + from.y;
}

bool PlatformMgr::checkDeforming(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide)
{
    if ((flags & IGNORE_DEFORMING) != 0)
        return false;

    const DeformingPlatform& rope = static_cast<const DeformingPlatform&>(platform);
    Vec3& position = *linkedPosition;
    fx32 x = position.x & Game::wrapX;
    fx32 y = position.y;
    if (!isSameLayer(groupID, rope.layerID) || (flags & RISING) != 0 || owner == rope.owner)
        return false;
    if (x <= rope.pointStart.x || x >= rope.pointEnd.x)
        return false;

    fx32 surface;
    if (x < rope.bendPoint1Abs.x)
        surface = getHeightAt(x, rope.pointStart, rope.bendPoint1Abs);
    else if (x < rope.bendPoint2Abs.x)
        surface = getHeightAt(x, rope.bendPoint1Abs, rope.bendPoint2Abs);
    else
        surface = getHeightAt(x, rope.bendPoint2Abs, rope.pointEnd);
    if (!isAtSurface(y, surface, CATCH_BELOW, onGround))
        return false;

    position.y = surface;
    angle = rope.angle;
    distance = x - rope.pointStart.x;
    if (distance < ROPE_END) {
        distance = ROPE_END;
        position.x = rope.pointStart.x + ROPE_END;
    } else {
        fx32 last = rope.pointEnd.x - rope.pointStart.x - ROPE_END;
        if (distance > last) {
            distance = last;
            position.x = rope.pointEnd.x - ROPE_END;
        }
    }
    return true;
}

bool PlatformMgr::checkByDistance(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide)
{
    Vec3& position = *linkedPosition;
    u16 platformFlags = platform.flags;
    if (isRefused(*this, platformFlags))
        return false;

    fx32 x = position.x & Game::wrapX;
    fx32 y = position.y;
    fx32 depth = (platformFlags & Platform::CATCH_DEEP) != 0 ? CATCH_BELOW_DEEP : CATCH_BELOW;
    fx32 startX = wrapOffset + platform.pointStart.x;
    fx32 startY = platform.pointStart.y;
    fx32 endX = wrapOffset + platform.pointEnd.x;
    s16 slope = platform.angle;
    if (wide != 0) {
        fx32 reachX = FX_Mul(WIDE_REACH, FX_Cos(slope));
        fx32 reachY = FX_Mul(WIDE_REACH, FX_Sin(slope));
        if ((platformFlags & Platform::EXACT_LEFT) == 0) {
            startX -= reachX;
            startY -= reachY;
        } else {
            wide = false;
        }
        if ((platformFlags & Platform::EXACT_RIGHT) == 0)
            endX += reachX;
    }

    // Seen along the platform.
    Vec2 end = rotate(endX - startX, platform.pointEnd.y - startY, -slope);
    Vec2 offset = rotate(x - startX, y - startY, -slope);
    if (!canStandOn(*this, platform) || offset.x < 0 || offset.x >= end.x)
        return false;

    bool caught = false;
    if (&platform == lastPlatform)
        platformFlags &= ~Platform::CATCH_FALLEN_THROUGH;
    if ((platformFlags & Platform::CATCH_FROM_BELOW) != 0) {
        caught = isBelowSurface(offset.y, 0, onGround);
    } else if ((platformFlags & Platform::CATCH_FALLEN_THROUGH) != 0 && !anonymous) {
        caught = offset.y <= 0 && owner->lastPosition.y >= platform.lastStart.y;
    } else {
        if ((platformFlags & Platform::CATCH_RISING) != 0
            || ((platformFlags & Platform::ONLY_WHEN_FASTER) != 0 && platform.rise > owner->velocity.y))
            flags &= ~RISING;
        if ((flags & RISING) != 0) {
            Vec2 lastOffset = rotate(owner->lastPosition.x - startX, owner->lastPosition.y - startY, -slope);
            if (lastOffset.y > -FX32(1))
                flags &= ~RISING;
        }
        if ((flags & RISING) == 0)
            caught = isAtSurface(offset.y, 0, depth, onGround);
    }
    if (!caught)
        return false;

    angle = platform.angle;
    distance = offset.x;
    if (wide != 0)
        distance -= WIDE_REACH;
    position.x = startX + FX_Mul(distance, FX_Cos(slope));
    position.y = startY + FX_Mul(distance, FX_Sin(slope));
    return true;
}

bool PlatformMgr::checkByHeight(Platform& platform, u32 onGround, u32 flags, fx32 wrapOffset, u32 wide)
{
    Vec3& position = *linkedPosition;
    u16 platformFlags = platform.flags;
    if (isRefused(*this, platformFlags))
        return false;

    fx32 x = position.x & Game::wrapX;
    fx32 y = position.y;
    fx32 depth = (platformFlags & Platform::CATCH_DEEP) != 0 ? CATCH_BELOW_DEEP : CATCH_BELOW;
    fx32 startX = wrapOffset + platform.pointStart.x;
    fx32 startY = platform.pointStart.y;
    fx32 endX = wrapOffset + platform.pointEnd.x;
    if (wide != 0) {
        fx32 reachX = FX_Mul(WIDE_REACH, FX_Cos(platform.angle));
        fx32 reachY = FX_Mul(WIDE_REACH, FX_Sin(platform.angle));
        if ((platformFlags & Platform::EXACT_LEFT) == 0) {
            startX -= reachX;
            startY -= reachY;
        } else {
            wide = false;
        }
        if ((platformFlags & Platform::EXACT_RIGHT) == 0)
            endX += reachX;
    }
    if (!canStandOn(*this, platform) || x < startX || x >= endX)
        return false;

    Vec2 offset;
    offset.x = x - startX;
    offset.y = FX_Div(FX_Mul(offset.x, platform.pointStep.y), platform.pointStep.x);
    fx32 surface = offset.y + startY;

    bool caught = false;
    if (&platform == lastPlatform)
        platformFlags &= ~Platform::CATCH_FALLEN_THROUGH;
    if ((platformFlags & Platform::CATCH_FROM_BELOW) != 0) {
        caught = isBelowSurface(y, surface, onGround);
    } else if ((platformFlags & Platform::CATCH_FALLEN_THROUGH) != 0 && !anonymous) {
        caught = y <= surface && owner->lastPosition.y >= platform.lastStart.y;
    } else {
        if ((platformFlags & Platform::CATCH_RISING) != 0
            || ((platformFlags & Platform::ONLY_WHEN_FASTER) != 0 && platform.rise > owner->velocity.y))
            flags &= ~RISING;
        if ((flags & RISING) == 0)
            caught = isAtSurface(y, surface, depth, onGround);
    }
    if (!caught)
        return false;

    angle = platform.angle;
    distance = offset.length();
    if (wide != 0)
        distance -= WIDE_REACH;
    position.y = surface;
    return true;
}

inline void PlatformMgr::land(Platform& platform)
{
    platformType = platform.type;
    if (linkedCollisionMgr == NULL)
        return;
    if (platform.modifier != TILE_MODIFIER_NONE) {
        linkedCollisionMgr->setBottomModifier((TileModifier)platform.modifier);
    } else {
        s16 slope = angle;
        if (slope < 0)
            slope = -slope;
        if (slope >= 0x3000)
            linkedCollisionMgr->setBottomModifier(TILE_MODIFIER_STAIRS);
    }
}

static inline bool areEntitiesFrozen()
{
    return (Stage::actorFreezeFlag & ACTOR_CATEGORY_ENTITIES) != 0;
}

bool PlatformMgr::checkWrap(Platform& platform, u32 onGround, u32 flags, u32 wide)
{
    const TypeFunction& function = typeFunctions[platform.type][areEntitiesFrozen()];
    bool caught = (this->*function)(platform, onGround, flags, 0, wide);
    if (!caught)
        caught = (this->*function)(platform, onGround, flags, Game::wrapX + 1, wide);
    if (!caught)
        caught = (this->*function)(platform, onGround, flags, -(Game::wrapX + 1), wide);
    if (caught)
        land(platform);
    return caught;
}

bool PlatformMgr::check(Platform& platform, u32 onGround, u32 flags, u32 wide)
{
    bool caught = (this->*typeFunctions[platform.type][areEntitiesFrozen()])(platform, onGround, flags, 0, wide);
    if (caught)
        land(platform);
    return caught;
}

void PlatformMgr::setAngle(s16 angle, u32 platformFlags)
{
    this->angle = (platformFlags & Platform::KEEP_UPRIGHT) != 0 ? 0 : angle;
}

void PlatformMgr::initFunctions(u32 wrapType)
{
    checkFunction = checkFunctions[wrapType];
}

bool PlatformMgr::acquirePlatform()
{
    if (platform == NULL)
        return false;
    for (PlatformMgr* manager = platform->managers; manager != NULL; manager = manager->next) {
        if (manager == this)
            return false;
    }
    head = platform;
    next = head->managers;
    head->managers = this;
    return true;
}

void PlatformMgr::releasePlatform()
{
    platform = NULL;
}

bool PlatformMgr::updateCurrent(u32 onGround, u32 flags, u32 wide)
{
    if (platform == NULL)
        return false;
    lastPlatform = platform;
    if (platform->linked && (this->*checkFunction)(*platform, onGround, flags, wide))
        return true;
    platform = NULL;
    return false;
}

bool PlatformMgr::update(u32 onGround, u32 flags, u32 wide)
{
    highestSurface = 0x80000000;
    u8 frozen = Stage::actorFreezeFlag & ACTOR_CATEGORY_ENTITIES;
    lastPlatform = head;
    head = NULL;
    platform = NULL;
    for (Platform* other = Platform::listTail; other != NULL; other = other->prev) {
        if (!(this->*checkFunction)(*other, onGround, flags, wide))
            continue;
        if (frozen == 0 || (other->owner != NULL && (frozen & other->owner->actorCategory) == 0))
            platform = other;
    }
    return platform != NULL;
}

Platform* PlatformMgr::getPlatform()
{
    return head != NULL ? head : platform;
}

void PlatformMgr::setPlatform(Platform* platform)
{
    head = platform;
    this->platform = platform;
}

void PlatformMgr::init(Vec3* position, u8 groupID)
{
    owner = static_cast<StageActor*>(Stage::anonymousActor);
    linkedPosition = position;
    this->groupID = groupID;
    flags = 0;
    anonymous = true;
}

void PlatformMgr::init(StageActor* owner, u8 groupID)
{
    this->owner = owner;
    linkedPosition = &owner->position;
    this->groupID = groupID;
    flags = 0;
    anonymous = false;
}

PlatformMgr::~PlatformMgr()
{
}

PlatformMgr::PlatformMgr()
{
    head = NULL;
    linkedCollisionMgr = NULL;
}
