// ov088
#include "Actors/DrawBridge.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "System/Heap.hpp"

enum { FILE_DRAW_BRIDGE_TEXTURES = 0x4EE };

enum { TIME_UNIT = 30 };

#define DEFAULT_OPEN_ANGLE 0x3000

// The bridge swings a few times where it stops, each time half as far.
#define BOUNCE_SPEED 0x100
#define BOUNCE_ACCEL 0x20
enum { BOUNCE_COUNT = 3 };

RotatingPlatformInfo DrawBridge::platformInfos[HALF_COUNT] = {
    { FX32(-16), 0, 0, FX32(16), 0, 0, 0 },
    { FX32(16), 0, 0, 0, FX32(-16), 0, 0 }
};

const DrawBridge::StateFunction DrawBridge::beginFunctions[STATE_COUNT] = {
    &DrawBridge::beginDown,
    &DrawBridge::beginRising,
    &DrawBridge::beginBounceUp,
    &DrawBridge::beginUp,
    &DrawBridge::beginFalling,
    &DrawBridge::beginBounceDown
};

const DrawBridge::StateFunction DrawBridge::updateFunctions[STATE_COUNT] = {
    &DrawBridge::updateDown,
    &DrawBridge::updateRising,
    &DrawBridge::updateBounceUp,
    &DrawBridge::updateUp,
    &DrawBridge::updateFalling,
    &DrawBridge::updateBounceDown
};

const ActorProfile DrawBridge::profile = { DrawBridge::construct, 0xE6, 0xC1, DrawBridge::loadResources };

bool DrawBridge::loadResources()
{
    LiftPicture::loadFile(FILE_DRAW_BRIDGE_TEXTURES);
    return true;
}

bool DrawBridge::isMeantDown(bool isDown)
{
    if (eventMask == 0) {
        timer--;
        bool isTimeUp = timer == 0;
        return isDown ? !isTimeUp : isTimeUp;
    }
    if (eventOpens)
        return !(Stage::events & eventMask);
    return (Stage::events & eventMask) != 0;
}

void DrawBridge::updatePlatforms()
{
    for (s32 i = 0; i < HALF_COUNT; i++) {
        for (PlatformMgr* manager = platforms[i].managers; manager != NULL; manager = manager->next) {
            if (manager->owner->actorType == ACTOR_PLAYER)
                ((Player*)manager->owner)->sidesPushed |= Player::PUSHED_UP;
        }
    }
    platforms[0].angle = rotation.z;
    platforms[1].angle = -rotation.z;
}

void DrawBridge::updateState()
{
    if (stateBegins) {
        (this->*beginFunctions[state])();
        stateBegins = false;
    }
    (this->*updateFunction)();
}

void DrawBridge::switchState(State newState)
{
    state = newState;
    updateFunction = updateFunctions[newState];
    stateBegins = true;
}

void DrawBridge::updateBounceDown()
{
    rotation.z += bounceSpeed;
    bounceSpeed -= bounceAccel;
    if (bounceSpeed < -bounceStart) {
        bounceStart /= 2;
        bounceSpeed = bounceStart;
        bouncesLeft--;
        if (bouncesLeft == 0)
            switchState(STATE_DOWN);
    }
    updatePlatforms();
}

void DrawBridge::beginBounceDown()
{
    bounceStart = BOUNCE_SPEED;
    bounceSpeed = bounceStart;
    bounceAccel = BOUNCE_ACCEL;
    bouncesLeft = BOUNCE_COUNT;
}

void DrawBridge::updateFalling()
{
    rotation.z -= turnSpeed;
    if (rotation.z <= 0)
        switchState(STATE_BOUNCING_DOWN);
    updatePlatforms();
}

void DrawBridge::beginFalling()
{
}

void DrawBridge::updateUp()
{
    if (isMeantDown(false))
        switchState(STATE_FALLING);
    updatePlatforms();
}

void DrawBridge::beginUp()
{
    timer = (settings >> SETTING_TIME_UP_SHIFT & 0xF) * TIME_UNIT;
}

void DrawBridge::updateBounceUp()
{
    rotation.z -= bounceSpeed;
    bounceSpeed -= bounceAccel;
    if (bounceSpeed < -bounceStart) {
        bounceStart /= 2;
        bounceSpeed = bounceStart;
        bouncesLeft--;
        if (bouncesLeft == 0)
            switchState(STATE_UP);
    }
    updatePlatforms();
}

void DrawBridge::beginBounceUp()
{
    bounceStart = BOUNCE_SPEED;
    bounceSpeed = bounceStart;
    bounceAccel = BOUNCE_ACCEL;
    bouncesLeft = BOUNCE_COUNT;
}

void DrawBridge::updateRising()
{
    rotation.z += turnSpeed;
    if (rotation.z >= openAngle)
        switchState(STATE_BOUNCING_UP);
    updatePlatforms();
}

void DrawBridge::beginRising()
{
}

void DrawBridge::updateDown()
{
    if (!isMeantDown(true))
        switchState(STATE_RISING);
}

void DrawBridge::beginDown()
{
    timer = (settings >> SETTING_TIME_DOWN_SHIFT & 0xF) * TIME_UNIT;
}

bool DrawBridge::updateMain()
{
    updateState();
    platforms[0].follow();
    platforms[1].follow();
    destroyInactive(0);
    return true;
}

s32 DrawBridge::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    Vec3 offset(0, 0, 0);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    for (s32 i = 0; i < HALF_COUNT; i++) {
        Vec3 halfPlace(place);
        halfPlace.x += pictureX[i];
        G3_PushMtx();
        pictures[i].render(halfPlace, offset, halfWidth, angle.z);
        G3_PopMtx(1);
    }
    return 1;
}

void DrawBridge::onCleanupResources()
{
}

s32 DrawBridge::onDestroy()
{
    return 1;
}

bool DrawBridge::onPrepareResources()
{
    for (s32 i = 0; i < HALF_COUNT; i++) {
        if (!pictures[i].load(FILE_DRAW_BRIDGE_TEXTURES))
            return false;
    }
    return true;
}

s32 DrawBridge::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);

    openAngle = (settings >> SETTING_ANGLE_SHIFT & 0xF) << 11;
    if (openAngle == 0)
        openAngle = DEFAULT_OPEN_ANGLE;
    rotation.z = openAngle;
    // Any number but 0 is one and the same speed; with 0 it stands still.
    turnSpeed = (settings >> SETTING_SPEED_SHIFT & 0xF) << 6;
    if (turnSpeed != 0)
        turnSpeed = 0x40;
    eventOpens = settings & SETTING_EVENT_OPENS;
    switchState(STATE_UP);
    pictures[0].setup(0);
    pictures[1].setup(LiftPicture::MIRRORED);

    Vec3 widthScale((settings >> SETTING_WIDTH_SHIFT) << 12, FX32(1), FX32(1));
    if (widthScale.x == 0)
        widthScale.x = FX32(1);
    for (s32 i = 0; i < HALF_COUNT; i++) {
        platformInfos[i].angle = i != 0 ? -rotation.z : rotation.z;
        platforms[i].init(this, platformInfos[i], &widthScale);
        platforms[i].type = PLATFORM_ROTATING_STEEP;
        platforms[i].link();
    }
    halfWidth = FX_Mul(widthScale.x, FX32(16));
    pictureX[0] = -halfWidth;
    pictureX[1] = halfWidth;
    collisionType = COLLISION_UNK1;
    return 1;
}

Object* DrawBridge::construct()
{
    return new DrawBridge;
}
