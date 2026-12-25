#include "System/Clock.hpp"
#include "Nitro/Os.hpp"

u32 Clock::getMicroSeconds()
{
    return OS_TicksToMicroSeconds(OS_GetTick());
}

void Clock::init()
{
    OS_InitTick();
}
