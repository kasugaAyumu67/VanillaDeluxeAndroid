// ov088
#include "Actors/WheelLift.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/G3d.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_AXLE_MODEL = 0x4A9,
    FILE_WHEEL_LIFT_TEXTURES = 0x613
};

#define LIFT_WIDTH FX32(96)
#define PLATFORM_HEIGHT FX32(8)
#define PLATFORM_HALF_WIDTH FX32(52)

enum { WHEEL_RADIUS = 96 };             // pixels

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

const s16 WheelLift::turnSpeeds[2] = { 0x80, -0x80 };

const ActorProfile WheelLift::profile = { WheelLift::construct, 0xBA, 0xE7, WheelLift::loadResources };

s32 WheelLift::onDestroy()
{
    removePlatforms();
    return 1;
}

s32 WheelLift::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool WheelLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    updatePlatforms();
    return true;
}

s32 WheelLift::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    picture.setup(0);
    scale.x = FX32(2);
    scale.y = FX32(2);
    scale.z = FX32(2);
    rotation.z = 0;
    initPlatforms();
    placePlatforms();
    turnSpeed = turnSpeeds[(settings & SETTING_CLOCKWISE) >> 16];
    updateFunction = NULL;
    needsEvent = settings & SETTING_EVENT;
    if (needsEvent)
        switchState(&WheelLift::hiddenState, NULL);
    else
        switchState(&WheelLift::turnState, NULL);
    return 1;
}

bool WheelLift::turnState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        rotation.z = 0;
        linkPlatforms();
        renderFunction = &WheelLift::renderAll;
    } else if (updateStep != -1) {
        if (needsEvent && !(Stage::events & eventMask)) {
            switchState(&WheelLift::hiddenState, NULL);
        } else {
            rotation.z += turnSpeed;
            placePlatforms();
        }
    }
    return true;
}

bool WheelLift::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &WheelLift::renderNothing;
        unlinkPlatforms();
    } else if (updateStep != -1) {
        if (Stage::events & eventMask)
            switchState(&WheelLift::turnState, NULL);
    }
    return true;
}

void WheelLift::linkPlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++)
        platform->link();
}

void WheelLift::unlinkPlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++)
        platform->unlink();
}

void WheelLift::placePlatforms()
{
    s32 angle = rotation.z;
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++) {
        platform->center.x = FX_Cos(angle) * WHEEL_RADIUS;
        platform->center.y = FX_Sin(angle) * WHEEL_RADIUS;
        angle += 0x4000;
    }
}

void WheelLift::renderLifts()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++) {
        Vec3 place(position);
        place.x += platform->center.x;
        place.y += platform->center.y;
        place.x = toWholePixels(place.x);
        place.y = toWholePixels(place.y);
        G3_LoadMtx43(&Game::viewMatrix);
        static const Vec3 offset(-LIFT_WIDTH / 2, FX32(8), 0);
        picture.render(place, offset, LIFT_WIDTH, 0);
    }
}

void WheelLift::updatePlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++)
        platform->follow();
}

void WheelLift::removePlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++)
        platform->unlink();
}

void WheelLift::initPlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + LIFT_COUNT; platform++)
        platform->init(this, 0, 0, PLATFORM_HEIGHT, PLATFORM_HALF_WIDTH, -PLATFORM_HALF_WIDTH, 0, 0, NULL);
}

bool WheelLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool WheelLift::switchState(StateFunction function, void* arg)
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

void WheelLift::renderAll()
{
    NNS_G3dGeFlushBuffer();
    renderLifts();
    Vec3 place(position);
    place.z -= FX32(0.25);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    axle.drawAt(Game::modelMatrix, &scale);
}

void WheelLift::renderNothing()
{
}

bool WheelLift::onPrepareResources()
{
    if (!axle.create(FS::Cache::getFile(FILE_AXLE_MODEL), 0, 0))
        return false;
    return picture.load(FILE_WHEEL_LIFT_TEXTURES);
}

bool WheelLift::loadResources()
{
    FS::Cache::loadFile(FILE_AXLE_MODEL, false);
    LiftPicture::loadFile(FILE_WHEEL_LIFT_TEXTURES);
    return resetDepth();
}

Object* WheelLift::construct()
{
    return new WheelLift;
}
