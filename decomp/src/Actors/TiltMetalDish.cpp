// ov048
#include "Actors/TiltMetalDish.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Physics/PlatformMgr.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_CHAIN = 0x5FB,
    FILE_DISH = 0x5FF
};

#define HALF_WIDTH FX32(100)

#define TILT_SPEED_LIMIT 0x7F
#define TILT_ACCEL_LIMIT 0x40
#define TILT_FRICTION_SHIFT 5
#define TILT_RETURN 8                           // once it is that slow

#define WOBBLE_SPEED_LIMIT FX32(2)
#define WOBBLE_ACCEL_LIMIT FX32(2)
#define WOBBLE_LIMIT FX32(32)
#define WOBBLE_RETURN 0x100
#define PLAYER_WEIGHT 0x155

const u16 TiltMetalDish::tiltAngleLimits[4] = { 0x2A00, 0x1500, 0xA80, 0x540 };

const ActorProfile TiltMetalDish::profile = { construct, 0xA9, 0xD0, loadResources };

static inline s32 clamp(s32 value, s32 limit)
{
    return Math::atMost(Math::atLeast(value, -limit), limit);
}

void TiltMetalDish::getEnds(fx32& left, fx32& right)
{
    fx32 halfWidth = FX_Mul(FX_Cos(tiltAngle), FX32(96));
    right = position.x + halfWidth;
    left = position.x - halfWidth;
}

s32 TiltMetalDish::onDestroy()
{
    platform.unlink();
    return true;
}

s32 TiltMetalDish::onRender()
{
    Vec3 dish(position);
    dish.z += FX32(1);
    MTX::setTranslation(Game::modelMatrix, dish.x, dish.y, dish.z);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    models[MODEL_DISH].drawAt(Game::modelMatrix, &scale);

    Vec3 chain(position);
    chain.y -= FX32(4);
    MTX::setTranslation(Game::modelMatrix, chain.x, chain.y, chain.z);
    models[MODEL_CHAIN].drawAt(Game::modelMatrix, &scale);
    return true;
}

bool TiltMetalDish::updateMain()
{
    updateState();
    platform.angle = tiltAngle;
    platform.follow();
    destroyInactive(0);
    return true;
}

s32 TiltMetalDish::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    originalY = position.y;
    wobbleOffset = 0;
    wobbleVelocity = 0;
    wobbleAccel = 0;
    tiltAngleLimit = tiltAngleLimits[settings & SETTING_ANGLE_LIMIT];
    tiltVelocity = 0;
    tiltAngle = 0;
    tiltAccel = getTiltAccelFromAngle();
    updateFunction = NULL;
    switchState(&TiltMetalDish::mainState, NULL);
    platform.init(this, 0, 0, 0, HALF_WIDTH, -HALF_WIDTH, 0, 0, NULL);
    platform.link();
    return true;
}

bool TiltMetalDish::mainState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        tiltVelocity = clamp(tiltVelocity + tiltAccel, TILT_SPEED_LIMIT);
        attenuateTiltAngle();
        tiltAngle += tiltVelocity;
        if (tiltAngle > tiltAngleLimit)
            tiltAngle = tiltAngleLimit;
        else if (tiltAngle < -tiltAngleLimit)
            tiltAngle = -tiltAngleLimit;
        tiltAccel = getTiltAccelFromAngle();
        rotation.z = tiltAngle;
        updateChainWobble();
        updateBalance();
    }
    return true;
}

void TiltMetalDish::updateChainWobble()
{
    fx32 newVelocity = clamp(wobbleVelocity + wobbleAccel, WOBBLE_SPEED_LIMIT);
    wobbleVelocity = newVelocity;
    attenuateChainWobble();
    wobbleOffset = clamp(wobbleOffset + newVelocity, WOBBLE_LIMIT);
    position.y = originalY + wobbleOffset;
    wobbleAccel = clamp(-wobbleOffset >> 5, WOBBLE_ACCEL_LIMIT);
}

void TiltMetalDish::attenuateChainWobble()
{
    wobbleVelocity -= wobbleVelocity >> 5;
    if (wobbleVelocity > -WOBBLE_RETURN && wobbleVelocity < WOBBLE_RETURN) {
        if (wobbleOffset < 0) {
            wobbleOffset += WOBBLE_RETURN;
            if (wobbleOffset > 0)
                wobbleOffset = 0;
        } else if (wobbleOffset > 0) {
            wobbleOffset -= WOBBLE_RETURN;
            if (wobbleOffset < 0)
                wobbleOffset = 0;
        }
    }
}

void TiltMetalDish::attenuateTiltAngle()
{
    s32 newVelocity = tiltVelocity - (tiltVelocity >> TILT_FRICTION_SHIFT);
    tiltVelocity = newVelocity;
    if (newVelocity > -TILT_RETURN && newVelocity < TILT_RETURN) {
        if (tiltAngle < 0) {
            tiltAngle += TILT_RETURN;
            if (tiltAngle > 0)
                tiltAngle = 0;
        } else if (tiltAngle > 0) {
            tiltAngle -= TILT_RETURN;
            if (tiltAngle < 0)
                tiltAngle = 0;
        }
    }
}

void TiltMetalDish::updateBalance()
{
    s32 balance = 0;
    fx32 weight = 0;
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        StageActor* actor = manager->owner;
        if (actor->actorType == ACTOR_PLAYER) {
            weight -= PLAYER_WEIGHT;
            balance += ((position.x - actor->position.x) >> 12) * 0xC0 >> 8;
        }
    }
    tiltAccel = clamp(tiltAccel + balance, TILT_ACCEL_LIMIT);
    wobbleAccel = clamp(wobbleAccel + weight, WOBBLE_ACCEL_LIMIT);
}

s32 TiltMetalDish::getTiltAccelFromAngle() const
{
    return clamp(-tiltAngle >> 8, TILT_ACCEL_LIMIT);
}

void TiltMetalDish::updateState()
{
    (this->*updateFunction)(NULL);
}

bool TiltMetalDish::switchState(StateFunction function, void* arg)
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

bool TiltMetalDish::onPrepareResources()
{
    if (!models[MODEL_CHAIN].create(FS::Cache::getFile(FILE_CHAIN), 0, 0))
        return false;
    return models[MODEL_DISH].create(FS::Cache::getFile(FILE_DISH), 0, 0);
}

bool TiltMetalDish::loadResources()
{
    FS::Cache::loadFile(FILE_CHAIN, false);
    FS::Cache::loadFile(FILE_DISH, false);
    return true;
}

Object* TiltMetalDish::construct()
{
    return new TiltMetalDish;
}
