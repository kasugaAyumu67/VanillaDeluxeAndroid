#include "Nitro/Pxi.hpp"
#include "Nitro/Snd.hpp"

extern "C" {
void PxiFifoCallback(s32 tag, u32 data, BOOL error);
void SNDi_CallAlarmHandler(u32 message);

// In the CPU's own data memory.
SNDAlarmHandler SNDi_AlarmHandlers[SND_ALARM_COUNT] = { { NULL, NULL, 0 } };
}

void PxiFifoCallback(s32, u32 data, BOOL)
{
    u32 state = OS_DisableInterrupts();
    SNDi_CallAlarmHandler(data);
    OS_RestoreInterrupts(state);
}

// The number comes back with the alarm: a message for one that is over doesn't count.
void SNDi_CallAlarmHandler(u32 message)
{
    const SNDAlarmHandler& alarm = SNDi_AlarmHandlers[message & 0xFF];
    u8 id = message >> 8;
    if (id == alarm.id && alarm.function != NULL)
        alarm.function(alarm.arg);
}
