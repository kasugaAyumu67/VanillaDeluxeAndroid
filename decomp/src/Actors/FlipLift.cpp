// ov100
#include "Actors/FlipLift.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_LONG = 0x5BE,
    FILE_SHORT = 0x5BF
};

enum {
    FIRST_WAIT_TIME = 64,
    WAIT_TIME = 96,
    TURN_TIME = 64
};

#define TURN_SPEED 0x200                    // half a turn in TURN_TIME

const u32 FlipLift::modelFiles[2] = { FILE_SHORT, FILE_LONG };
const ActorProfile FlipLift::profile = { FlipLift::construct, 0xA4, 0xCB, FlipLift::loadResources };

s32 FlipLift::onDestroy()
{
    platforms[0].unlink();
    platforms[1].unlink();
    return 1;
}

s32 FlipLift::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    model.matrix = Game::modelMatrix;
    model.draw(&scale);
    return 1;
}

bool FlipLift::updateMain()
{
    updateState(0);
    platforms[0].angle = rotation.z;
    platforms[1].angle = rotation.z + 0x8000;
    platforms[0].follow();
    platforms[1].follow();
    destroyInactive(0);
    return true;
}

s32 FlipLift::onCreate()
{
    s32 longer = settings & SETTING_LONG;
    isLong = longer;
    if (!LiftBase::onCreate())
        return 0;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);

    s32 tiles = (longer + 1) * 4;
    fx32 halfWidth = tiles * HALF_TILE + FX32(4);
    platforms[0].init(this, 0, 0, FX32(8), halfWidth, -halfWidth, 0, 0, NULL);
    platforms[0].link();
    platforms[1].init(this, 0, 0, FX32(8), halfWidth, -halfWidth, -0x8000, 0, NULL);
    platforms[1].link();
    rotation.z = 0;
    waitTimer = FIRST_WAIT_TIME;
    updateFunction = 0;
    switchState(&FlipLift::waitState, 0);
    return 1;
}

bool FlipLift::turnState(s32 arg)
{
    if (updateStep == 0) {
        updateStep++;
        turnTimer = TURN_TIME;
    } else if (updateStep == -1) {
        rotation.z &= 0x8000;               // exactly half a turn
    } else {
        rotation.z += TURN_SPEED;
        turnTimer--;
        if (turnTimer == 0) {
            waitTimer = WAIT_TIME;
            switchState(&FlipLift::waitState, 0);
        }
    }
    return true;
}

bool FlipLift::waitState(s32 arg)
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    } else if (updateStep != -1) {
        waitTimer--;
        if (waitTimer == 0)
            switchState(&FlipLift::turnState, 0);
    }
    return true;
}

bool FlipLift::updateState(s32 arg)
{
    return (this->*updateFunction)(arg);
}

bool FlipLift::switchState(StateFunction function, s32 arg)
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

bool FlipLift::onPrepareResources()
{
    return model.create(FS::Cache::getFile(modelFiles[isLong & 1]), 0, 0);
}

bool FlipLift::loadResources()
{
    FS::Cache::loadFile(FILE_SHORT, false);
    FS::Cache::loadFile(FILE_LONG, false);
    return LiftBase::resetDepth();
}

Object* FlipLift::construct()
{
    return new FlipLift;
}
