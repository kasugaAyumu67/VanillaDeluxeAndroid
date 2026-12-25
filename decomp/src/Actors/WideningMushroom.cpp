// ov090
#include "Actors/WideningMushroom.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Sound/SND.hpp"
#include "System/Heap.hpp"

enum {
    SFX_WIDEN = 0x12D,
    SFX_SHRINK = 0x12E
};

#define CAP_HEIGHT FX32(24)             // between narrow and wide
#define CAP_SWING FX32(8)
#define EDGE_WIDTH FX32(14)             // the top platform's part above the end pieces
#define SLOPE_WIDTH 0xB509
#define SLOPE_ANGLE 0x2000

// How long each state takes, in frames.
enum {
    STAY_TIME = 80,
    SHAKE_TIME = 32,
    PAUSE_TIME = 16,
    CHANGE_TIME = 46,

    // When they begin.
    NARROW_SHAKE_START = STAY_TIME,
    NARROW_PAUSE_START = NARROW_SHAKE_START + SHAKE_TIME,
    WIDEN_START = NARROW_PAUSE_START + PAUSE_TIME,
    WIDE_START = WIDEN_START + CHANGE_TIME,
    WIDE_SHAKE_START = WIDE_START + STAY_TIME,
    WIDE_PAUSE_START = WIDE_SHAKE_START + SHAKE_TIME,
    SHRINK_START = WIDE_PAUSE_START + PAUSE_TIME,
    CYCLE_TIME = SHRINK_START + CHANGE_TIME
};

#define NARROW_ANGLE 0
#define WIDE_ANGLE (-0x8000)
#define CHANGE_STEP 0x2C8               // of widthAngle
#define SHAKE_STEP 0x800

const fx32 WideningMushroom::halfRanges[2] = { FX32(64), FX32(24) };

const ActorProfile WideningMushroom::profile = {
    WideningMushroom::construct, 0xC1, 0xEF, WideningMushroom::loadResources
};

static inline u16 getShake(u16 shakeAngle)
{
    s16 shake = FX_Sin(shakeAngle);
    return shake + (shake >> 2);
}

s32 WideningMushroom::onDestroy()
{
    platforms.unlink();
    return 1;
}

s32 WideningMushroom::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(pictureWidth);
    return 1;
}

bool WideningMushroom::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    lastWidth = width;
    platforms.follow();
    return true;
}

s32 WideningMushroom::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    fx32 newHeight = ((settings & SETTING_HEIGHT) + 2) * FX32(16);
    spawnPosition.x = position.x;
    spawnPosition.y = position.y;
    spawnPosition.z = position.z;
    position.y -= newHeight;
    capSwing = CAP_SWING;
    picture.setup(position, newHeight, CAP_HEIGHT + CAP_SWING);
    halfRange = halfRanges[(settings & SETTING_NARROW) >> 8];
    height = newHeight;
    platforms.init(this, 0, newHeight, 0, SLOPE_WIDTH, SLOPE_ANGLE);
    platforms.setModifier(TILE_MODIFIER_NO_SLIDING);
    platforms.link();
    width = 0;
    pictureWidth = 0;
    widthAngle = NARROW_ANGLE;
    shakeAngle = 0;
    timer = 0;
    startCycle();
    updatePlatforms();
    lastWidth = width;
    return 1;
}

void WideningMushroom::startCycle()
{
    s32 time = Game::actorTimer;
    if (settings & SETTING_OTHER_TURN)
        time += CYCLE_TIME / 2;
    u32 frame = FX_ModS32(time & 0x7FFFFFFF, CYCLE_TIME);
    if (frame < NARROW_SHAKE_START) {
        widthAngle = NARROW_ANGLE;
        timer = NARROW_SHAKE_START - frame;
        switchState(&WideningMushroom::narrowState, NULL);
        width = getWidth(widthAngle);
        pictureWidth = width;
    } else if (frame < NARROW_PAUSE_START) {
        widthAngle = NARROW_ANGLE;
        shakeAngle = (frame - NARROW_SHAKE_START) * SHAKE_STEP;
        u16 shake = getShake(shakeAngle);
        timer = NARROW_PAUSE_START - frame;
        switchState(&WideningMushroom::narrowShakeState, NULL);
        width = getWidth(widthAngle);
        pictureWidth = getWidth(shake);
    } else if (frame < WIDEN_START) {
        widthAngle = NARROW_ANGLE;
        timer = WIDEN_START - frame;
        switchState(&WideningMushroom::narrowPauseState, NULL);
        width = getWidth(widthAngle);
        pictureWidth = width;
    } else if (frame < WIDE_START) {
        widthAngle = (frame - WIDEN_START) * CHANGE_STEP;
        timer = WIDE_START - frame;
        switchState(&WideningMushroom::widenState, NULL);
        width = getWidth(widthAngle);
        pictureWidth = width;
    } else if (frame < WIDE_SHAKE_START) {
        widthAngle = WIDE_ANGLE;
        timer = WIDE_SHAKE_START - frame;
        switchState(&WideningMushroom::wideState, NULL);
        width = getWidth(widthAngle);
        pictureWidth = width;
    } else if (frame < WIDE_PAUSE_START) {
        widthAngle = WIDE_ANGLE;
        shakeAngle = (frame - WIDE_SHAKE_START) * SHAKE_STEP;
        u16 shake = getShake(shakeAngle);
        timer = WIDE_PAUSE_START - frame;
        switchState(&WideningMushroom::wideShakeState, NULL);
        width = getWidth(widthAngle);
        pictureWidth = getWidth(shake + 0x8000);
    } else if (frame < SHRINK_START) {
        widthAngle = WIDE_ANGLE;
        timer = SHRINK_START - frame;
        switchState(&WideningMushroom::widePauseState, NULL);
        width = getWidth(widthAngle);
        pictureWidth = width;
    } else {
        widthAngle = (frame - SHRINK_START) * CHANGE_STEP + WIDE_ANGLE;
        timer = CYCLE_TIME - frame;
        switchState(&WideningMushroom::shrinkState, NULL);
        width = getWidth(widthAngle);
        pictureWidth = width;
    }
}

bool WideningMushroom::narrowPauseState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep == -1) {
        timer = CHANGE_TIME;
    } else {
        timer--;
        if (timer == 0)
            switchState(&WideningMushroom::widenState, NULL);
    }
    return true;
}

bool WideningMushroom::narrowShakeState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        SND::playSFX(SFX_WIDEN, &position);
    } else if (updateStep == -1) {
        widthAngle = NARROW_ANGLE;
        timer = PAUSE_TIME;
    } else {
        timer--;
        if (timer == 0) {
            switchState(&WideningMushroom::narrowPauseState, NULL);
        } else {
            u16 shake = getShake(shakeAngle);
            shakeAngle += SHAKE_STEP;
            pictureWidth = getWidth(shake);
        }
    }
    return true;
}

bool WideningMushroom::narrowState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep == -1) {
        shakeAngle = 0;
        timer = SHAKE_TIME;
    } else {
        timer--;
        if (timer == 0)
            switchState(&WideningMushroom::narrowShakeState, NULL);
    }
    return true;
}

bool WideningMushroom::shrinkState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep == -1) {
        widthAngle = NARROW_ANGLE;
        timer = STAY_TIME;
    } else {
        timer--;
        if (timer == 0) {
            switchState(&WideningMushroom::narrowState, NULL);
        } else {
            widthAngle += CHANGE_STEP;
            if (widthAngle >= 0)
                widthAngle = NARROW_ANGLE;
        }
        width = getWidth(widthAngle);
        updatePlatforms();
        pictureWidth = width;
    }
    return true;
}

bool WideningMushroom::widePauseState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep == -1) {
        timer = CHANGE_TIME;
    } else {
        timer--;
        if (timer == 0)
            switchState(&WideningMushroom::shrinkState, NULL);
    }
    return true;
}

bool WideningMushroom::wideShakeState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        SND::playSFX(SFX_SHRINK, &position);
    } else if (updateStep == -1) {
        widthAngle = WIDE_ANGLE;
        timer = PAUSE_TIME;
    } else {
        timer--;
        if (timer == 0) {
            switchState(&WideningMushroom::widePauseState, NULL);
        } else {
            u16 shake = getShake(shakeAngle);
            shakeAngle += SHAKE_STEP;
            pictureWidth = getWidth(shake + 0x8000);
        }
    }
    return true;
}

bool WideningMushroom::wideState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep == -1) {
        shakeAngle = 0;
        timer = SHAKE_TIME;
    } else {
        timer--;
        if (timer == 0)
            switchState(&WideningMushroom::wideShakeState, NULL);
    }
    return true;
}

bool WideningMushroom::widenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep == -1) {
        widthAngle = WIDE_ANGLE;
        timer = STAY_TIME;
    } else {
        timer--;
        if (timer == 0) {
            switchState(&WideningMushroom::wideState, NULL);
        } else {
            widthAngle += CHANGE_STEP;
            if (widthAngle < 0)
                widthAngle = WIDE_ANGLE;
        }
        width = getWidth(widthAngle);
        updatePlatforms();
        pictureWidth = width;
    }
    return true;
}

void WideningMushroom::updatePlatforms()
{
    moveRiders();
    placePlatforms();
}

// PlatformMgr::distance counts from a platform's left end.
void WideningMushroom::moveRiders()
{
    RotatingPlatform& top = platforms.platforms[MushroomPlatforms::TOP];
    RotatingPlatform& right = platforms.platforms[MushroomPlatforms::RIGHT];
    RotatingPlatform& left = platforms.platforms[MushroomPlatforms::LEFT];
    PlatformMgr* manager;
    if (updateFunction == &WideningMushroom::shrinkState) {
        // Places are from the middle, so everybody comes nearer to it, also those on the slopes, whose width stays.
        fx64c scale;
        if (lastWidth > -FX32(1) && lastWidth < FX32(1))
            scale = width << 20;                // over 1 pixel, but without the upper half
        else
            scale = FX_DivFx64c(width, lastWidth);

        for (manager = left.managers; manager != NULL; manager = manager->next) {
            if (isRollingShell(*manager)) {
                manager->flags |= PlatformMgr::NOT_CARRIED_SIDEWAYS;
            } else {
                fx32 x = manager->distance - lastWidth / 2 - (SLOPE_WIDTH + EDGE_WIDTH);
                fx32 distance = FX_MulFx64c(x, scale) + width / 2 + (SLOPE_WIDTH + EDGE_WIDTH);
                manager->distance = MATH_MAX(distance, 0);
            }
        }
        for (manager = top.managers; manager != NULL; manager = manager->next) {
            if (isRollingShell(*manager)) {
                manager->flags |= PlatformMgr::NOT_CARRIED_SIDEWAYS;
            } else {
                fx32 x = manager->distance - lastWidth / 2 - EDGE_WIDTH;
                manager->distance = FX_MulFx64c(x, scale) + width / 2 + EDGE_WIDTH;
            }
        }
        for (manager = right.managers; manager != NULL; manager = manager->next) {
            if (isRollingShell(*manager)) {
                manager->flags |= PlatformMgr::NOT_CARRIED_SIDEWAYS;
            } else {
                fx32 x = manager->distance + lastWidth / 2 + EDGE_WIDTH;
                fx32 distance = FX_MulFx64c(x, scale) - width / 2 - EDGE_WIDTH;
                manager->distance = MATH_MIN(distance, SLOPE_WIDTH);
            }
        }
    } else {
        // Places are from the left slope's end, and the whole mushroom counts.
        const fx32 ends = 2 * (SLOPE_WIDTH + EDGE_WIDTH);
        fx64c scale = FX_DivFx64c(width + ends, lastWidth + ends);

        for (manager = left.managers; manager != NULL; manager = manager->next) {
            if (isRollingShell(*manager)) {
                manager->flags |= PlatformMgr::NOT_CARRIED_SIDEWAYS;
            } else {
                fx32 distance = FX_MulFx64c(manager->distance, scale);
                manager->distance = MATH_MAX(distance, 0);
            }
        }
        for (manager = top.managers; manager != NULL; manager = manager->next) {
            if (isRollingShell(*manager))
                manager->flags |= PlatformMgr::NOT_CARRIED_SIDEWAYS;
            else
                manager->distance = FX_MulFx64c(manager->distance + SLOPE_WIDTH, scale) - SLOPE_WIDTH;
        }
        for (manager = right.managers; manager != NULL; manager = manager->next) {
            if (isRollingShell(*manager)) {
                manager->flags |= PlatformMgr::NOT_CARRIED_SIDEWAYS;
            } else {
                fx32 x = manager->distance + SLOPE_WIDTH + lastWidth + 2 * EDGE_WIDTH;
                fx32 distance = FX_MulFx64c(x, scale) - SLOPE_WIDTH - width - 2 * EDGE_WIDTH;
                manager->distance = MATH_MIN(distance, SLOPE_WIDTH);
            }
        }
    }
}

bool WideningMushroom::isRollingShell(const PlatformMgr& manager)
{
    StageActor* rider = manager.owner;
    return rider->actorType == ACTOR_STAGE_ENTITY && ((StageEntity*)rider)->updateStateID == UPDATE_ROLLING;
}

void WideningMushroom::placePlatforms()
{
    fx32 half = (width >> 1) + EDGE_WIDTH;
    platforms.platforms[MushroomPlatforms::TOP].setBase(-half, half);
    RotatingPlatform& right = platforms.platforms[MushroomPlatforms::RIGHT];
    right.center.x = half;
    right.center.y = height;
    RotatingPlatform& left = platforms.platforms[MushroomPlatforms::LEFT];
    left.center.x = -half;
    left.center.y = height;
}

fx32 WideningMushroom::getWidth(u16 angle)
{
    fx16 cos = FX_Cos(angle);
    picture.setCapHeight(FX_Mul(capSwing, cos) + CAP_HEIGHT);
    return FX_Mul(halfRange, -cos) + halfRange;
}

bool WideningMushroom::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool WideningMushroom::switchState(StateFunction function, void* arg)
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

bool WideningMushroom::onPrepareResources()
{
    return picture.load();
}

bool WideningMushroom::loadResources()
{
    WideningMushroomPicture::loadFiles();
    return resetDepth();
}

Object* WideningMushroom::construct()
{
    return new WideningMushroom;
}
