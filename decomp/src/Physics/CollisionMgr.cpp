// ov000
#include "Physics/TileSensor.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Particle.hpp"
#include "Physics/PlatformMgr.hpp"

// What the surfaces do to who stands on them, coins, and setting everything up.

u16 CollisionMgr::cachedTileX;
u16 CollisionMgr::cachedTileY;
u32 CollisionMgr::lastPlayerUpdate;
s32 CollisionMgr::ignoreBlocks;

CollisionMgr::ModifierFunction CollisionMgr::bottomSensorModifiers[MODIFIER_COUNT] = {
    &CollisionMgr::modifierConveyorBeltRight,
    &CollisionMgr::modifierConveyorBeltLeft,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierQuicksand,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone,
    &CollisionMgr::modifierNone
};

void CollisionMgr::modifierConveyorBeltLeft()
{
    if (bottomSensor->flags & SENSOR_NO_CONVEYORS)
        return;
    appliedForce.x = bottomTileType & TILE_CONVEYOR_FAST ? -FX32(1) : -FX32(0.5);
}

void CollisionMgr::modifierConveyorBeltRight()
{
    if (bottomSensor->flags & SENSOR_NO_CONVEYORS)
        return;
    appliedForce.x = bottomTileType & TILE_CONVEYOR_FAST ? FX32(1) : FX32(0.5);
}

void CollisionMgr::modifierQuicksand()
{
    if (bottomSensor->flags & SENSOR_NO_QUICKSAND)
        return;
    if (linkedVelocity->y <= 0)
        appliedForce.y = -FX32(0.2109375);
}

void CollisionMgr::modifierNone()
{
}

bool CollisionMgr::setBottomModifier(TileModifier modifier)
{
    u32 flags = (TileType)(modifier << 12) & (TILE_SURFACE | TILE_ID);
    bottomModifier = tileModifiers[TILE_MODIFIER(flags)];
    bottomModifierFlags = flags;
    return bottomModifier != MODIFIER_QUICKSAND;
}

bool CollisionMgr::switchBottomModifier(TileType type)
{
    u32 flags = type & (TILE_SURFACE | TILE_ID);
    u8 modifier = tileModifiers[TILE_MODIFIER(flags)];
    if (bottomModifier > modifier) {
        bottomModifier = modifier;
        bottomModifierFlags = flags;
    }
    return bottomModifier != MODIFIER_QUICKSAND;
}

bool CollisionMgr::switchBottomModifierNoStairs(TileType type)
{
    if ((type & TILE_SURFACE) == TILE_STAIRS)
        type &= ~TILE_SURFACE;
    return switchBottomModifier(type);
}

// Whether something that comes to a slope doesn't take it: NOTHING if it does.
CollisionMgr::Result CollisionMgr::calculateSlopeCollision(TileType type, SensorFlags flags)
{
    fx32 speed = linkedVelocity->x;
    s32 direction = speed < 0;
    if (collisionResult & GROUND_SLOPE) {
        if (flags & SENSOR_KEEP_OFF_SLOPES && slopeDirection == SLOPE_ASCENDING && direction == lastMoveDirection) {
            if (lastBottomModifier == MODIFIER_7)
                return SLOPE_BLOCKED;
            if (getSlopeDirection(direction, (SlopeType)(type & TILE_ID)) != SLOPE_ASCENDING)
                return GROUND_TILE;
        }
        return NOTHING;
    }

    // From flat ground: fast ones fly off where it goes steeply down.
    if (slopeSteepness[type & TILE_ID] != STEEPNESS_1X2)
        return NOTHING;
    if (MATH_ABS(speed) <= FX32(1.5))
        return NOTHING;
    if (direction != 0)
        return slopeGoesUpRight[type & TILE_ID] ? GROUND_TILE : NOTHING;
    return slopeGoesUpRight[type & TILE_ID] == true ? NOTHING : GROUND_TILE;
}

void CollisionMgr::spawnCoinParticles(const Vec3& position, TileType type)
{
    enum { PARTICLE_BLUE_COIN = 0x95 };

    if (type == TILE_COIN_BLUE)
        Particle::Handler::createParticle(PARTICLE_BLUE_COIN, position);
    else
        Particle::Handler::createGlitterStars(position.x, position.y, position.z);
}

void CollisionMgr::collectCoin(u32 x, u32 y, TileType type, const Vec3& position)
{
    if (Game::isVS())
        StageEntity::spawnRedCoinNumber(position, Game::getPlayerCoins(playerID), playerID);
    Game::addPlayerCoin(playerID);
    Game::addPlayerScore(playerID, 100);
    if (type != TILE_EMPTY)
        Stage::stageLayout->changeTile(x, y, 0);
    spawnCoinParticles(position, type);
    SND::playSFX(SFX_COIN, &position);
}

bool CollisionMgr::getSideSensorSize(Vec3& size, u8 direction)
{
    if (sideSensor == NULL)
        return false;
    if (sideSensor->flags & SENSOR_LINE) {
        const LineSensorV& line = *(const LineSensorV*)sideSensor;
        size.x = line.x;
        size.y = MATH_MIN(line.top, line.bottom);
        size.z = MATH_MAX(line.top, line.bottom);
    } else {
        const PointSensor& point = *(const PointSensor*)sideSensor;
        size.x = point.x;
        size.y = point.y;
        size.z = point.y;
    }
    if (direction != 0)
        size.x = MIRROR_X(size.x);
    return true;
}

static inline bool getSensorSize(const CollisionMgr::Sensor* const& sensor, Vec3& size)
{
    typedef const CollisionMgr::LineSensorH* Line;
    typedef const CollisionMgr::PointSensor* Point;

    if (sensor == NULL)
        return false;
    if (sensor->flags & CollisionMgr::SENSOR_LINE) {
        size.x = MATH_MIN(((Line)sensor)->left, ((Line)sensor)->right);
        size.y = MATH_MAX(((Line)sensor)->left, ((Line)sensor)->right);
        size.z = ((Line)sensor)->y;
    } else {
        size.x = ((Point)sensor)->x;
        size.y = ((Point)sensor)->x;
        size.z = ((Point)sensor)->y;
    }
    return true;
}

bool CollisionMgr::getTopSensorSize(Vec3& size)
{
    return getSensorSize(topSensor, size);
}

bool CollisionMgr::getBottomSensorSize(Vec3& size)
{
    return getSensorSize(bottomSensor, size);
}

void CollisionMgr::init(Vec3* position, Vec3* velocity, s8* playerID_, const Sensor* bottomSensor_, const Sensor* topSensor_,
                        const Sensor* sideSensor_, const LineSensorV* climbSensor_)
{
    owner = NULL;
    bottomSensor = bottomSensor_;
    topSensor = topSensor_;
    sideSensor = sideSensor_;
    climbSensor = climbSensor_;
    linkedPosition = position;
    linkedVelocity = velocity;
    linkedPlayerID = playerID_;
    playerID = *linkedPlayerID;
}

void CollisionMgr::init(StageActor* owner_, const Sensor* bottomSensor_, const Sensor* topSensor_, const Sensor* sideSensor_,
                        const LineSensorV* climbSensor_)
{
    owner = owner_;
    bottomSensor = bottomSensor_;
    topSensor = topSensor_;
    sideSensor = sideSensor_;
    climbSensor = climbSensor_;
    linkedPosition = &owner->position;
    linkedVelocity = &owner->velocity;
    linkedPlayerID = &owner->linkedPlayerID;
    playerID = *linkedPlayerID;
}

void CollisionMgr::clearCollision()
{
    collisionResult = NOTHING;
    bottomResult = NOTHING;
    groundSlopeType = SLOPE_EDGE;
    ceilingSlopeType = SLOPE_EDGE;
    slopeDirection = SLOPE_NONE;
    bottomModifier = MODIFIER_NONE;
    topModifier = MODIFIER_NONE;
    sideModifier[0] = MODIFIER_NONE;
    sideModifier[1] = MODIFIER_NONE;
    damageFlags = DAMAGE_NONE;
    attached = false;
    stackedSlope = false;
    lastStackedSlope = false;
    appliedForce.x = 0;
    appliedForce.y = 0;
    appliedForce.z = 0;
}

void CollisionMgr::reset()
{
    bottomSensor = NULL;
    topSensor = NULL;
    sideSensor = NULL;
    playerID = -1;
    clearCollision();
}

CollisionMgr::~CollisionMgr()
{
}

CollisionMgr::CollisionMgr()
{
    reset();
    linkedPlatformMgr = NULL;
    ignoreBlocks = false;
}
