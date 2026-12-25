// ov010
#include "Game/StageItems.hpp"

const ActorProfile MultiCoinTimer::profile = { MultiCoinTimer::construct, 0x13, 0x1A, NULL };

MultiCoinTimer::~MultiCoinTimer()
{
}

s32 MultiCoinTimer::onDestroy()
{
    return 1;
}

void MultiCoinTimer::onCleanupResources()
{
}

s32 MultiCoinTimer::onRender()
{
    return 1;
}

s32 MultiCoinTimer::onUpdate()
{
    if (timeLeft != 0)
        timeLeft--;
    return 1;
}

s32 MultiCoinTimer::onCreate()
{
    timeLeft = settings & SETTING_LONG ? 512 : 200;
    return 1;
}

Object* MultiCoinTimer::construct()
{
    return new MultiCoinTimer;
}
