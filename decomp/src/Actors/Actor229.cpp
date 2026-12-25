// ov099
#include "Actors/Actor229.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"

enum { LEVEL_MAX = 3, LEVEL_TIME = 2 };

const Actor229::StateFunction Actor229::beginFunctions[STATE_COUNT] = {
    &Actor229::beginOff, &Actor229::beginRise, &Actor229::beginOn, &Actor229::beginFall
};
const Actor229::StateFunction Actor229::updateFunctions[STATE_COUNT] = {
    &Actor229::offState, &Actor229::riseState, &Actor229::onState, &Actor229::fallState
};

const ActorProfile Actor229::profile = { Actor229::construct, 0xE5, 0xC0, Actor229::loadResources };

bool Actor229::loadResources()
{
    return true;
}

void Actor229::updateState()
{
    if (stateBegins) {
        (this->*beginFunctions[stateID])();
        stateBegins = false;
    }
    (this->*updateFunction)();
}

void Actor229::switchState(s32 newStateID)
{
    stateID = newStateID;
    updateFunction = updateFunctions[newStateID];
    stateBegins = true;
}

void Actor229::fallState()
{
    levelTimer--;
    if (levelTimer != 0)
        return;
    levelTimer = LEVEL_TIME;
    level--;
    if (level == 0)
        switchState(STATE_OFF);
}

void Actor229::beginFall()
{
    StageLayout::unk020CAC9C &= ~flag;
    levelTimer = 1;
}

void Actor229::onState()
{
    if (!isEventOn())
        switchState(STATE_FALLING);
}

void Actor229::beginOn()
{
}

void Actor229::riseState()
{
    levelTimer--;
    if (levelTimer != 0)
        return;
    levelTimer = LEVEL_TIME;
    level++;
    if (level >= LEVEL_MAX)
        switchState(STATE_ON);
}

void Actor229::beginRise()
{
    StageLayout::unk020CAC9C |= flag;
    levelTimer = 1;
}

void Actor229::offState()
{
    if (isEventOn())
        switchState(STATE_RISING);
}

void Actor229::beginOff()
{
}

bool Actor229::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 Actor229::onRender()
{
    return 1;
}

void Actor229::onCleanupResources()
{
}

s32 Actor229::onDestroy()
{
    return 1;
}

s32 Actor229::onCreate()
{
    u32 bits = settings;
    direction = bits >> SETTING_DIRECTION_SHIFT & 1;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    unk40C = bits >> SETTING_UNK24_SHIFT & 0xF;
    if (unk40C < 1)
        unk40C = 1;
    if (unk40C > 4)
        unk40C = 4;
    u8 number = bits >> SETTING_NUMBER_SHIFT & 0xF;
    if (number < 1)
        number = 1;
    if (number > 3)
        number = 3;
    flag = 1 << (number - 1);
    if (isEventOn()) {
        level = LEVEL_MAX;
        switchState(STATE_ON);
        StageLayout::unk020CAC9C |= flag;
    } else {
        level = 0;
        switchState(STATE_OFF);
        StageLayout::unk020CAC9C &= ~flag;
    }
    collisionType = COLLISION_UNK1;
    return 1;
}

Object* Actor229::construct()
{
    return new Actor229;
}
