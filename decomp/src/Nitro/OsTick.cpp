#include "Nitro/OsInternal.hpp"

#define REG_TIMER0_COUNT (*(volatile u16*)0x04000100)
#define REG_TIMER0_CONTROL (*(volatile u16*)0x04000102)
#define TIMER_ENABLE 0x80
#define TIMER_IRQ 0x40
#define TIMER_DIV_64 1
#define TICK_COUNTER_MASK 0xFFFFFFFFFFFFULL

extern "C" {
void OSi_CountUpTick();

u16 OSi_ReservedTimers;                 // a bit for each
u16 OSi_UseTick;
BOOL OSi_NeedsTickReset;                // nothing sets it
volatile OSTick OSi_TickCounter;
}

// The timer counts the low 16 bits, and its interrupt the rest.
OSTick OS_GetTick()
{
    u32 state = OS_DisableInterrupts();
    u16 low = REG_TIMER0_COUNT;
    OSTick high = OSi_TickCounter & TICK_COUNTER_MASK;
    if ((REG_IF & OS_IE_TIMER(0)) && !(low & 0x8000))      // it ran over, and the interrupt couldn't come yet
        high++;
    OS_RestoreInterrupts(state);
    return high << 16 | low;
}

void OSi_SetTimerReserved(s32 timer)
{
    OSi_ReservedTimers |= 1 << timer;
}

u32 OS_GetTickLo()
{
    return REG_TIMER0_COUNT;
}

static inline void restartTimer()
{
    REG_TIMER0_CONTROL = 0;
    REG_TIMER0_COUNT = 0;
    REG_TIMER0_CONTROL = TIMER_ENABLE | TIMER_IRQ | TIMER_DIV_64;
}

void OSi_CountUpTick()
{
    OSi_TickCounter++;
    if (OSi_NeedsTickReset) {
        restartTimer();
        OSi_NeedsTickReset = false;
    }
    OSi_EnterTimerCallback(OSi_TICK_TIMER, (OSIrqCallback)OSi_CountUpTick, NULL);
}

void OS_InitTick()
{
    if (OSi_UseTick)
        return;
    OSi_UseTick = true;
    OSi_SetTimerReserved(OSi_TICK_TIMER);
    OSi_TickCounter = 0;
    restartTimer();
    OS_SetIrqFunction(OS_IE_TIMER(OSi_TICK_TIMER), OSi_CountUpTick);
    OS_EnableIrqMask(OS_IE_TIMER(OSi_TICK_TIMER));
    OSi_NeedsTickReset = false;
}
