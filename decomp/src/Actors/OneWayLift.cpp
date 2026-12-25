// ov088
#include "Actors/OneWayLift.hpp"
#include "Game/Stage.hpp"
#include "Game/Game.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"

#define PLATFORM_HEIGHT FX32(8)
#define PLATFORM_MARGIN FX32(4)

#define HIGHEST_Y FX32(-296)            // for SETTING_STAYS_BELOW

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

const VecFx32Pair OneWayLift::velocities[SPEED_COUNT][DIRECTION_COUNT] = {
    { { 0, FX32(1) }, { 0, FX32(-1) }, { FX32(1), 0 }, { FX32(-1), 0 } },
    { { 0, FX32(0.5) }, { 0, FX32(-0.5) }, { FX32(0.5), 0 }, { FX32(-0.5), 0 } },
    { { 0, FX32(0.25) }, { 0, FX32(-0.25) }, { FX32(0.25), 0 }, { FX32(-0.25), 0 } }
};

const ActorProfile OneWayLift::profile = { OneWayLift::construct, 0xAE, 0xD5, Lift::loadResources };

s32 OneWayLift::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 OneWayLift::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool OneWayLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    return true;
}

s32 OneWayLift::onCreate()
{
    if (!Lift::onCreate())
        return 0;
    accelV = 0;
    u32 tiles = (settings & SETTING_WIDTH) + 1;
    if (tiles < 2)
        tiles = 2;
    width = tiles * TILE_SIZE;
    pictureOffset.x = -tiles * (TILE_SIZE / 2);
    pictureOffset.y = FX32(8);
    pictureOffset.z = 0;
    picture.setup(0);
    fx32 halfWidth = tiles * (TILE_SIZE / 2) + PLATFORM_MARGIN;
    platform.init(this, 0, 0, PLATFORM_HEIGHT, halfWidth, -halfWidth, 0, 0, NULL);
    staysBelow = (settings & SETTING_STAYS_BELOW) >> 20;
    updateFunction = NULL;
    needsEvent = settings & SETTING_EVENT;
    if (needsEvent) {
        spawnPosition.x = position.x;
        spawnPosition.y = position.y;
        spawnPosition.z = position.z;
        switchState(&OneWayLift::hiddenState, NULL);
    } else {
        switchState(&OneWayLift::waitState, NULL);
    }
    return 1;
}

void OneWayLift::renderLift()
{
    Vec3 place(position);
    place.x = toWholePixels(place.x);
    place.y = toWholePixels(place.y);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(place, pictureOffset, width, 0);
}

void OneWayLift::renderNothing()
{
}

bool OneWayLift::moveState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        u32 speed = (settings & SETTING_SPEED) >> 24;
        if (speed >= SPEED_COUNT)
            speed = SPEED_COUNT - 1;
        const VecFx32Pair& direction = velocities[speed][(settings & SETTING_DIRECTION) >> 16];
        velocity.x = direction.x;
        velocity.y = direction.y;
        velocity.z = 0;
        targetVelocity.x = direction.x;
        targetVelocity.y = direction.y;
        targetVelocity.z = 0;
    } else if (updateStep != -1) {
        applyVelocity();
        if (staysBelow && position.y > HIGHEST_Y)
            position.y = HIGHEST_Y;
        pushPlayer();
        if (needsEvent && !(Stage::events & eventMask)) {
            platform.unlink();
            switchState(&OneWayLift::hiddenState, NULL);
        }
        platform.follow();
    }
    return true;
}

bool OneWayLift::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        platform.link();
        renderFunction = &OneWayLift::renderLift;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    } else if (updateStep != -1) {
        if (needsEvent && !(Stage::events & eventMask)) {
            platform.unlink();
            switchState(&OneWayLift::hiddenState, NULL);
        } else if (pushPlayer()) {
            switchState(&OneWayLift::moveState, NULL);
        }
        platform.follow();
    }
    return true;
}

bool OneWayLift::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &OneWayLift::renderNothing;
        position.x = spawnPosition.x;
        position.y = spawnPosition.y;
        position.z = spawnPosition.z;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    } else if (updateStep != -1) {
        if (Stage::events & eventMask)
            switchState(&OneWayLift::waitState, NULL);
    }
    return true;
}

bool OneWayLift::pushPlayer()
{
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        if (manager->owner->actorType == ACTOR_PLAYER) {
            ((Player*)manager->owner)->sidesPushed |= Player::PUSHED_UP;
            return true;
        }
    }
    return false;
}

bool OneWayLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool OneWayLift::switchState(StateFunction function, void* arg)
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

Object* OneWayLift::construct()
{
    return new OneWayLift;
}
