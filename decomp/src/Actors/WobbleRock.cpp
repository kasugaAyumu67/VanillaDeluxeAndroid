// ov048
#include "Actors/WobbleRock.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_MODEL = 0x4B2 };

enum { SFX_ROCK_TIPS = 0x83 };

#define SIZE FX32(2)
#define HEIGHT FX32(38)
#define HALF_WIDTH FX32(36)

#define TILT_ANGLE_LIMIT 0x2A00                 // here it falls
#define TILT_SPEED_LIMIT 0x60
#define TILT_ACCEL_LIMIT 0x40

const ActorProfile WobbleRock::profile = { construct, 0xAA, 0xD1, loadResources };

s32 WobbleRock::onDestroy()
{
    platform.unlink();
    return true;
}

s32 WobbleRock::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

bool WobbleRock::updateMain()
{
    updateState();
    platform.angle = tiltAngle;
    platform.follow();
    destroyInactive(0);
    return true;
}

s32 WobbleRock::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    scale.x = SIZE;
    scale.y = SIZE;
    scale.z = SIZE;
    position.z = 0;
    tiltVelocity = 0;
    tiltAngle = 0;
    lastAngle = tiltAngle;
    updateFunction = NULL;
    switchState(&WobbleRock::mainState, NULL);
    platform.init(this, 0, 0, HEIGHT, HALF_WIDTH, -HALF_WIDTH, 0, 0, NULL);
    platform.link();
    return true;
}

bool WobbleRock::fallState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = 0;
        targetVelocity.y = FX32(-2);
        targetVelocity.z = 0;
        accelV = FX32(-0.1875);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
    }
    return true;
}

bool WobbleRock::mainState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        tiltAngle += tiltVelocity;
        if (tiltAngle <= -TILT_ANGLE_LIMIT) {
            tiltAngle = -TILT_ANGLE_LIMIT;
            switchState(&WobbleRock::fallState, NULL);
        } else if (tiltAngle >= TILT_ANGLE_LIMIT) {
            tiltAngle = TILT_ANGLE_LIMIT;
            switchState(&WobbleRock::fallState, NULL);
        }
        rotation.z = tiltAngle;
        updateBalance();
        if ((lastAngle >= 0 && tiltAngle < 0) || (lastAngle <= 0 && tiltAngle > 0))
            SND::playSFX(SFX_ROCK_TIPS, &position);
        lastAngle = tiltAngle;
    }
    return true;
}

void WobbleRock::updateBalance()
{
    s32 balance = 0;
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        StageActor* actor = manager->owner;
        if (actor->actorType == ACTOR_PLAYER)
            balance += (position.x - actor->position.x) >> 13;
    }
    balance = Math::atMost(Math::atLeast(balance, -TILT_ACCEL_LIMIT), TILT_ACCEL_LIMIT);
    tiltVelocity = Math::atMost(Math::atLeast(tiltVelocity + balance, -TILT_SPEED_LIMIT), TILT_SPEED_LIMIT);
}

void WobbleRock::updateState()
{
    (this->*updateFunction)(NULL);
}

bool WobbleRock::switchState(StateFunction function, void* arg)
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

bool WobbleRock::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

bool WobbleRock::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Object* WobbleRock::construct()
{
    return new WobbleRock;
}
