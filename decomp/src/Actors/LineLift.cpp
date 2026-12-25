// ov012
#include "Actors/LineLift.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Nitro/G3d.hpp"

#define LIFT_WIDTH FX32(64)
#define PLATFORM_HEIGHT FX32(8)
#define PLATFORM_HALF_WIDTH FX32(36)
#define END_SENSOR_X FX32(24)               // where it looks for the line's end

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

const s16 LineLift::speeds[2][4] = {
    { FX32(1), FX32(1.5), FX32(2), FX32(3) },
    { FX32(-1), FX32(-1.5), FX32(-2), FX32(-3) }
};

const ActorProfile LineLift::profile = { LineLift::construct, 0xB6, 0xDD, Lift::loadResources };

s32 LineLift::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 LineLift::onRender()
{
    if (isHidden())
        return 1;
    Vec3 place(position);
    place.x = toWholePixels(place.x);
    place.y = toWholePixels(place.y);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    static const Vec3 offset(-LIFT_WIDTH / 2, FX32(8), 0);
    picture.render(place, offset, LIFT_WIDTH, 0);
    return 1;
}

bool LineLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    updateSize();
    return true;
}

s32 LineLift::onCreate()
{
    if (!Lift::onCreate())
        return 0;
    picture.setup(0);
    hide();
    platform.init(this, 0, 0, PLATFORM_HEIGHT, PLATFORM_HALF_WIDTH, -PLATFORM_HALF_WIDTH, 0, 0, NULL);
    platform.flags = Platform::ONLY_WHEN_FASTER;
    u32 bits = settings;
    updateFunction = NULL;
    needsEvent = bits & SETTING_EVENT;
    if (needsEvent) {
        startPosition.x = position.x;
        startPosition.y = position.y;
        startPosition.z = position.z;
        if (Stage::events & Stage::spawningEvents) {
            platform.link();
            show();
            if ((bits & SETTING_WAITS) >> SETTING_WAITS_SHIFT)
                switchState(&LineLift::waitState, NULL);
            else
                switchState(&LineLift::moveState, NULL);
        } else {
            switchState(&LineLift::hiddenState, NULL);
        }
    } else {
        platform.link();
        show();
        if ((bits & SETTING_WAITS) >> SETTING_WAITS_SHIFT)
            switchState(&LineLift::waitState, NULL);
        else
            switchState(&LineLift::moveState, NULL);
    }
    return 1;
}

bool LineLift::moveState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        startLine();
    } else if (updateStep != -1) {
        if (needsEvent && !(Stage::events & eventMask)) {
            switchState(&LineLift::hiddenState, NULL);
        } else {
            line.update();
            Vec2 place = line.getPosition();
            position.x = place.x;
            position.y = place.y;
            platform.follow();
        }
    }
    return true;
}

bool LineLift::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (needsEvent && !(Stage::events & eventMask)) {
            switchState(&LineLift::hiddenState, NULL);
        } else {
            if (isPlayerOn())
                switchState(&LineLift::moveState, NULL);
            platform.follow();
        }
    }
    return true;
}

bool LineLift::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        shrink();
        platform.unlink();
    } else if (updateStep == -1) {
        position.x = startPosition.x;
        position.y = startPosition.y;
        position.z = startPosition.z;
        platform.link();
        grow();
    } else if (Stage::events & eventMask) {
        if ((settings & SETTING_WAITS) >> SETTING_WAITS_SHIFT)
            switchState(&LineLift::waitState, NULL);
        else
            switchState(&LineLift::moveState, NULL);
    }
    return true;
}

void LineLift::startLine()
{
    u32 bits = settings;
    u32 leftwards = (bits & SETTING_LEFTWARDS) >> SETTING_LEFTWARDS_SHIFT;
    fx32 speed = speeds[leftwards][(bits & SETTING_SPEED) >> SETTING_SPEED_SHIFT];
    line.create(Vec2(position.x, position.y), speed, false);
    line.setOffset(Vec2(END_SENSOR_X, 0), 1);
    line.setOffset(Vec2(-END_SENSOR_X, 0), 2);
    line.start();
}

bool LineLift::isPlayerOn() const
{
    for (PlatformMgr* rider = platform.managers; rider != NULL; rider = rider->next) {
        if (rider->owner->actorType == ACTOR_PLAYER)
            return true;
    }
    return false;
}

bool LineLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool LineLift::switchState(StateFunction function, void* arg)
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

Object* LineLift::construct()
{
    return new LineLift;
}
