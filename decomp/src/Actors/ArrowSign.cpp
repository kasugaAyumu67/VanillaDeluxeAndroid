// ov012
#include "Actors/ArrowSign.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_LEFT_MODEL = 0x615,
    FILE_RIGHT_MODEL = 0x616
};

#define SCALE FX32(1.125)
#define SMALL_SCALE FX32(0.5625)
#define MIDDLE_Y FX32(24)                   // what it turns around
#define SMALL_MIDDLE_Y FX32(12)

const fx32 ArrowSign::offsetsX[3] = { 0, FX32(-32), FX32(32) };
const s16 ArrowSign::angles[8] = { 0, 0x2000, 0x4000, 0x6000, -0x8000, -0x6000, -0x4000, -0x2000 };
const fx32 ArrowSign::offsetsY[4] = { 0, FX32(-32), FX32(-64), FX32(-96) };
const fx32 ArrowSign::smallOffsetsY[7] = { 0, FX32(-4), FX32(-8), FX32(-12), FX32(-16), FX32(-24), FX32(-28) };
const fx32 ArrowSign::smallOffsetsX[9] = {
    0, FX32(-4), FX32(4), FX32(-8), FX32(8), FX32(-16), FX32(16), FX32(-20), FX32(20)
};

const ArrowSign::StateFunction ArrowSign::mainFunction = &ArrowSign::mainState;
const ActorProfile ArrowSign::profile = { ArrowSign::construct, 0x4D, 0x59, ArrowSign::loadResources };

s32 ArrowSign::onDestroy()
{
    return 1;
}

void ArrowSign::onCleanupResources()
{
}

s32 ArrowSign::onRender()
{
    Vec3 modelPosition(position);
    Vec3s modelRotation(rotation);
    applyFireballWiggle();
    wrapPosition(modelPosition, &modelRotation, true);
    MTX::setTranslation(Game::modelMatrix, modelPosition.x, modelPosition.y, modelPosition.z);
    MTX::rotateY(Game::modelMatrix, modelRotation.y);
    MTX::rotateX(Game::modelMatrix, modelRotation.x);
    MTX::translate(Game::modelMatrix, 0, rotationTranslation.y, 0);
    MTX::rotateZ(Game::modelMatrix, modelRotation.z);
    MTX::translate(Game::modelMatrix, 0, -rotationTranslation.y, 0);
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return 1;
}

bool ArrowSign::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 ArrowSign::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    u32 bits = settings;
    isSmall = bits >> SETTING_SMALL_SHIFT & SETTING_MASK;
    rotation.z = angles[bits >> SETTING_ANGLE_SHIFT & SETTING_MASK];
    if (!isSmall) {
        position.x += offsetsX[bits >> SETTING_OFFSET_X_SHIFT & SETTING_MASK];
        position.y += offsetsY[bits >> SETTING_OFFSET_Y_SHIFT & SETTING_MASK];
    } else {
        position.x += smallOffsetsX[bits >> SETTING_OFFSET_X_SHIFT & SETTING_MASK];
        position.y += smallOffsetsY[bits >> SETTING_OFFSET_Y_SHIFT & SETTING_MASK];
    }
    position.z = 0;
    if (isSmall) {
        scale.x = SMALL_SCALE;
        scale.y = SMALL_SCALE;
        scale.z = SMALL_SCALE;
        rotationTranslation.x = 0;
        rotationTranslation.y = SMALL_MIDDLE_Y;
        renderOffset.x = 0;
        renderOffset.y = 0;
    } else {
        scale.x = SCALE;
        scale.y = SCALE;
        scale.z = SCALE;
        rotationTranslation.x = 0;
        rotationTranslation.y = MIDDLE_Y;
        renderOffset.x = 0;
        renderOffset.y = 0;
    }
    alpha = 0xFF;
    fogFlag = false;
    switchState(mainFunction);
    return 1;
}

bool ArrowSign::onPrepareResources()
{
    if (!(settings & SETTING_RIGHT))
        return model.create(FS::Cache::getFile(FILE_LEFT_MODEL), 0, 0);
    return model.create(FS::Cache::getFile(FILE_RIGHT_MODEL), 0, 0);
}

bool ArrowSign::mainState()
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1)
        doNothing();
    return true;
}

bool ArrowSign::doNothing()
{
    return false;
}

bool ArrowSign::updateState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    return (this->**updateFunction)();
}

bool ArrowSign::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool ArrowSign::loadResources()
{
    FS::Cache::loadFile(FILE_LEFT_MODEL, false);
    FS::Cache::loadFile(FILE_RIGHT_MODEL, false);
    return true;
}

Object* ArrowSign::construct()
{
    return new ArrowSign;
}
