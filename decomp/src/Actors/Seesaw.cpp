// ov089
#include "Actors/Seesaw.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Physics/PlatformMgr.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_MODEL = 0x5D4 };

enum { MAX_SPEED = 0x7F, LEAST_SPEED = 0x10 };

#define MAX_ANGLE 0x2000
#define LEVEL_ANGLE 0x400                   // less than that counts as level

#define PLATFORM_HEIGHT FX32(8)
#define PLATFORM_REACH FX32(132)

const ActorProfile Seesaw::profile = { Seesaw::construct, 0xAB, 0xD2, Seesaw::loadResources };

s32 Seesaw::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 Seesaw::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool Seesaw::updateMain()
{
    updateState(NULL);
    platform.angle = rotation.z;
    platform.follow();
    destroyInactive(0);
    return true;
}

s32 Seesaw::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    u32 bits = settings;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    rotation.z = 0;
    platform.init(this, 0, 0, PLATFORM_HEIGHT, PLATFORM_REACH, -PLATFORM_REACH, 0, LAYER_FRONT, NULL);
    platform.type = PLATFORM_ROTATING_STEEP;
    updateFunction = NULL;
    needsEvent = bits & SETTING_EVENT;
    if (needsEvent)
        switchState(&Seesaw::hiddenState, NULL);
    else
        switchState(&Seesaw::swingState, NULL);
    return 1;
}

void Seesaw::renderModel()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    model.drawAt(Game::modelMatrix, &scale);
}

void Seesaw::renderNothing()
{
}

bool Seesaw::swingState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &Seesaw::renderModel;
        platform.link();
        speed = 0;
        acceleration = 0;
    } else if (updateStep != -1) {
        s32 newSpeed = speed + acceleration;
        if (newSpeed < -MAX_SPEED)
            newSpeed = -MAX_SPEED;
        else if (newSpeed > MAX_SPEED)
            newSpeed = MAX_SPEED;
        s32 angle = rotation.z + newSpeed;
        if (angle > MAX_ANGLE) {
            newSpeed = -(newSpeed >> 1);
            angle = MAX_ANGLE;
        } else if (angle < -MAX_ANGLE) {
            newSpeed = -(newSpeed >> 1);
            angle = -MAX_ANGLE;
        }

        // With nobody on it, it swings back, faster while it still goes the wrong way.
        if (!updateLoad()) {
            if (angle > -LEVEL_ANGLE && angle < LEVEL_ANGLE) {
                acceleration = 0;
                if (newSpeed < 0) {
                    if (newSpeed > -LEAST_SPEED)
                        newSpeed = -LEAST_SPEED;
                } else if (newSpeed < LEAST_SPEED) {
                    newSpeed = LEAST_SPEED;
                }
            } else if (angle < 0) {
                acceleration = newSpeed < 0 ? 2 : 1;
            } else {
                acceleration = newSpeed > 0 ? -2 : -1;
            }
        }
        speed = newSpeed;
        rotation.z = angle;
        if (needsEvent && !(Stage::events & eventMask))
            switchState(&Seesaw::hiddenState, NULL);
    }
    return true;
}

bool Seesaw::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &Seesaw::renderNothing;
        platform.unlink();
    } else if (updateStep != -1) {
        if (Stage::events & eventMask)
            switchState(&Seesaw::swingState, NULL);
    }
    return true;
}

bool Seesaw::updateLoad()
{
    s32 load = 0;
    bool playerOnIt = false;
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        StageActor* actor = manager->owner;
        if (actor->actorType != ACTOR_PLAYER)
            continue;
        playerOnIt = true;
        if (actor->position.x < position.x)
            load += 2;
        else
            load -= 2;
    }
    if (playerOnIt)
        acceleration = load;
    return playerOnIt;
}

bool Seesaw::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool Seesaw::switchState(StateFunction function, void* arg)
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

bool Seesaw::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

bool Seesaw::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Object* Seesaw::construct()
{
    return new Seesaw;
}
