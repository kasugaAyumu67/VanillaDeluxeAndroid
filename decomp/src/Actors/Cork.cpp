// ov059
#include "Actors/Cork.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_CORK_MODEL = 0x5A4 };

enum { SFX_CORK_POP = 0x1C1 };

enum { PARTICLE_CORK_TRAIL = 0x9A };

#define FLY_VELOCITY FX32(8)
#define FLY_ROTATION 0x1000                 // each frame
#define HALF_WIDTH FX32(12)
#define HALF_HEIGHT FX32(24)

const ActorProfile Cork::profile = { Cork::construct, 0xCD, 0xFC, Cork::loadResources };

s32 Cork::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 Cork::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

bool Cork::updateMain()
{
    updateState();
    collider.updatePosition();
    return true;
}

s32 Cork::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    viewOffset.x = 0;
    viewOffset.y = 0;
    activeSize.x = 24;
    activeSize.y = 48;
    renderSize.x = 24;
    renderSize.y = 48;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    rotation.x = 0;
    collider.initEx(this, -HALF_WIDTH, HALF_HEIGHT, HALF_WIDTH, -HALF_HEIGHT, NULL, NULL, NULL, TILE_EMPTY, LAYER_FRONT,
                    NULL);
    collider.link();
    trailEmitter = 0;
    updateFunction = NULL;
    switchState(&Cork::closedState, NULL);
    return 1;
}

bool Cork::flyState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = FLY_VELOCITY;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = FLY_VELOCITY;
        targetVelocity.z = 0;
        accelV = 0;
        SND::playSFX(SFX_CORK_POP, &position);
    } else if (updateStep != -1) {
        if (destroyInactive(0))
            return true;
        applyVelocity();
        rotation.x += FLY_ROTATION;
        Vec3 trail(position.x, position.y - FX32(24), position.z);
        trailEmitter = Particle::Handler::runEmitter(trailEmitter, PARTICLE_CORK_TRAIL, trail, NULL, NULL, NULL, NULL);
    }
    return true;
}

bool Cork::closedState(void*)
{
    if (updateStep == 0)
        updateStep++;
    return true;
}

bool Cork::updateState()
{
    return (this->*updateFunction)(NULL);
}

bool Cork::switchState(StateFunction function, void* arg)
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

bool Cork::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_CORK_MODEL), 0, 0);
}

bool Cork::loadResources()
{
    FS::Cache::loadFile(FILE_CORK_MODEL, false);
    return true;
}

Object* Cork::construct()
{
    return new Cork;
}
