// ov082
#include "Actors/Snowball.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_MODEL = 0x55C };

enum {
    SFX_SNOWBALL_BREAK = 0xB6,
    SFX_SNOWBALL_ROLL = 0xB7
};

enum { PARTICLE_SNOW = 0xF2 };

#define FULL_SIZE FX32(4)
#define GROWTH 0x24
#define GROWTH_WAY FX32(1)                  // it rolls so far to grow
#define MODEL_SCALE FX32(0.25)              // for the size 1
#define BIG_SCALE FX32(0.75)                // from there on it breaks with a bigger puff
#define GRAVITY FX32(-0.1875)
#define FALL_SPEED FX32(-4)
#define SPIN 0x406

// The edges of its sensors and its radius for the size 1.
#define SENSOR_LEFT FX32(-4)
#define SENSOR_RIGHT FX32(3)
#define SENSOR_TOP FX32(8)
#define SENSOR_LOW FX32(6)
#define SENSOR_HIGH FX32(7)
#define SENSOR_SIDE FX32(7)
#define RADIUS FX32(7)

const CollisionMgr::LineSensorH Snowball::topSensor(CollisionMgr::SENSOR_LINE, SENSOR_LEFT, SENSOR_RIGHT, SENSOR_TOP);
const CollisionMgr::LineSensorH Snowball::bottomSensor(CollisionMgr::SENSOR_LINE, SENSOR_LEFT, SENSOR_RIGHT, 0);
const CollisionMgr::LineSensorV Snowball::sideSensor(CollisionMgr::SENSOR_LINE, SENSOR_LOW, SENSOR_HIGH, SENSOR_SIDE);
const AcConfig Snowball::acConfig = {
    { 0, FX32(8), RADIUS, RADIUS }, GROUP_ENTITY, ATTACK_ENTITY,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), 0, 0, activeCallback
};

const ActorProfile Snowball::profile = { Snowball::construct, SNOWBALL_ID, 0xB5, Snowball::loadResources };

void Snowball::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    s16 rotationY = rotation.y;
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
    rotation.y = rotationY;
}

bool Snowball::updateDefeatedMega()
{
    applyVelocity();
    updateVerticalVelocity();
    destroyInactive((properties & KEEP_INACTIVE) != 0 ? INACTIVE_KEEP : 0);
    return true;
}

bool Snowball::updateDefeated()
{
    updateVerticalVelocity();
    applyMovement();
    updateLiquids(GRAVITY);
    destroyInactive((properties & KEEP_INACTIVE) != 0 ? INACTIVE_KEEP : 0);
    return true;
}

void Snowball::onEntityHit()
{
    Vec3 center = Vec3::add(position, centerOffset);
    if (scale.x < BIG_SCALE)
        Particle::Handler::createSmokePuff(center);
    else
        Particle::Handler::createBigSmokePuff(center);
    destroy(true);
    SND::playSFX(SFX_SNOWBALL_BREAK, &center);
}

void Snowball::onBlockHit()
{
    direction = blockHitDirection;
    velocity.x = directionalDefeatedHVelocity[direction];
    velocity.y = FX32(3);
    velocity.z = 0;
}

s32 Snowball::onDestroy()
{
    return 1;
}

void Snowball::onCleanupResources()
{
}

s32 Snowball::onRender()
{
    Vec3 place = position;
    Vec3s angles = rotation;
    place.y += centerOffset.y;
    wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

bool Snowball::updateMain()
{
    updateState(NULL);
    destroyInactive(0);
    return true;
}

s32 Snowball::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
    activeSize.x = 64;
    activeSize.y = 64;
    viewOffset.x = 0;
    viewOffset.y = 8;
    renderSize.x = 64;
    renderSize.y = 64;
    scale.x = MODEL_SCALE;
    scale.y = MODEL_SCALE;
    scale.z = MODEL_SCALE;
    size = FX32(1);
    hitbox.x = 0;
    hitbox.y = FX32(8);
    hitbox.halfWidth = RADIUS;
    hitbox.halfHeight = RADIUS;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.config.rect = hitbox;
    activeCollider.shape = ActiveCollider::ROUND;
    activeCollider.link();
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    top = topSensor;
    bottom = bottomSensor;
    side = sideSensor;
    collisionMgr.init(this, &bottom, &top, &side, NULL);
    accelV = GRAVITY;
    targetVelocity.x = 0;
    targetVelocity.y = FALL_SPEED;
    targetVelocity.z = 0;
    switchState(&Snowball::mainState, NULL);
    return 1;
}

bool Snowball::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

bool Snowball::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

void Snowball::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    StageActor& actor = *other.owner;
    Snowball& ball = *(Snowball*)self.owner;
    u32 side = ball.isInFrontOfTarget(actor);
    if (actor.actorType == ACTOR_PLAYER) {
        Player& player = (Player&)actor;
        if (isBelowCamera(ball.position.y, self, player.linkedPlayerID))
            return;
        if (player.isMega() || player.isStarman() || (player.actionFlag & PlayerBase::ACTION_IN_SHELL)) {
            ball.collisionDirection = side ^ 1;
            ball.collisionType |= COLLISION_ENTITY;
            return;
        }
        player.dealDamage(ball, 0, FX32(4), DAMAGE_HIT);
    } else if (actor.actorType == ACTOR_STAGE_ENTITY) {
        if (!(other.config.detectAttacks & AC_BIT(ATTACK_ENTITY)) && actor.id != SNOWBALL_ID)
            return;
        StageEntity& entity = (StageEntity&)actor;
        entity.collisionDirection = side;
        entity.collisionType |= COLLISION_ENTITY;
        SND::playSFX(SFX_HIT, &ball.position);
    }
}

inline void Snowball::grow()
{
    size += GROWTH;
    if (size > FULL_SIZE)
        size = FULL_SIZE;
    fx32 newScale = FX_Mul(size, MODEL_SCALE);
    scale.x = newScale;
    scale.y = newScale;
    scale.z = newScale;

    fx32 left = FX_Mul(size, SENSOR_LEFT);
    top.left = left;
    bottom.left = left;
    fx32 right = FX_Mul(size, SENSOR_RIGHT);
    top.right = right;
    bottom.right = right;
    top.y = FX_Mul(size, SENSOR_TOP);
    side.top = FX_Mul(size, SENSOR_LOW);
    side.bottom = FX_Mul(size, SENSOR_HIGH);
    side.x = FX_Mul(size, SENSOR_SIDE);
    collisionMgr.init(this, &bottom, &top, &side, NULL);

    fx32 radius = FX_Mul(size, RADIUS);
    activeCollider.config.rect.halfWidth = radius;
    activeCollider.config.rect.halfHeight = radius;
    centerOffset.y = radius;
    activeCollider.config.rect.y = radius;
    viewOffset.y = radius >> 12;
}

bool Snowball::mainState(void*)
{
    if (updateStep == 0) {
        rolledWay = 0;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;

    direction = velocity.x > 0 ? RIGHT : LEFT;
    updateHorizontalVelocity();
    updateVerticalVelocity();
    applyMovement();
    CollisionMgr::Result ground = collisionMgr.updateGroundCollision();
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        rolledWay += MATH_ABS(velocity.x);
        if (rolledWay >= GROWTH_WAY) {
            rolledWay = 0;
            if (size < FULL_SIZE)
                grow();
        }
        velocity.y = 0;
        snowEmitter = Particle::Handler::runEmitter(snowEmitter, PARTICLE_SNOW, position, NULL, NULL, NULL, NULL);
        SND::playSFXContinuous(SFX_SNOWBALL_ROLL, &position);
    }
    // It breaks at walls and ceilings.
    if (collisionMgr.updateTopSensor(ground) != CollisionMgr::NOTHING) {
        collisionType |= COLLISION_ENTITY;
        return true;
    }
    collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
    if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
        collisionType |= COLLISION_ENTITY;
        return true;
    }
    if (velocity.x > 0)
        rotation.z -= SPIN;
    else
        rotation.z += SPIN;
    return true;
}

bool Snowball::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool Snowball::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

Object* Snowball::construct()
{
    return new Snowball;
}
