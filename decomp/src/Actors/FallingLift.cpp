// ov089
#include "Actors/FallingLift.hpp"
#include "Game/Game.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"

#define PLATFORM_HEIGHT FX32(8)
#define PLATFORM_MARGIN FX32(4)
#define GRAVITY FX32(-0.125)
#define FALL_SPEED FX32(-4)

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

const ActorProfile FallingLift::profile = { FallingLift::construct, 0xAD, 0xD4, Lift::loadResources };

s32 FallingLift::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 FallingLift::onRender()
{
    Vec3 place = position;
    place.x = toWholePixels(place.x);
    place.y = toWholePixels(place.y);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(place, pictureOffset, width, 0);
    return 1;
}

bool FallingLift::updateMain()
{
    updateState(NULL);
    platform.follow();
    destroyInactive(0);
    return true;
}

s32 FallingLift::onCreate()
{
    if (!Lift::onCreate())
        return 0;
    s32 tiles = ((settings & SETTING_WIDTH) + 1) * 2;
    width = tiles * TILE_SIZE;
    pictureOffset.x = -tiles * (TILE_SIZE / 2);
    pictureOffset.y = FX32(8);
    pictureOffset.z = 0;
    picture.setup(0);
    fx32 reach = tiles * (TILE_SIZE / 2) + PLATFORM_MARGIN;
    platform.init(this, 0, 0, PLATFORM_HEIGHT, reach, -reach, 0, LAYER_FRONT, NULL);
    platform.link();
    updateFunction = NULL;
    switchState(&FallingLift::waitState, NULL);
    return 1;
}

bool FallingLift::fallState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
        accelV = GRAVITY;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
    }
    return true;
}

bool FallingLift::waitState(void*)
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1 && isPlayerOnIt())
        switchState(&FallingLift::fallState, NULL);
    return true;
}

bool FallingLift::isPlayerOnIt() const
{
    for (const PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        if (manager->owner->actorType == ACTOR_PLAYER)
            return true;
    }
    return false;
}

bool FallingLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool FallingLift::switchState(StateFunction function, void* arg)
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

Object* FallingLift::construct()
{
    return new FallingLift;
}
