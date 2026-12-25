#include "Nitro/OsInternal.hpp"

// Functions called after a time, or at a line of the screen. The game sets both up and never uses them.

#define OS_IE_V_COUNT 4

struct OSAlarmQueue {
    OSAlarm* head;
    OSAlarm* tail;
};

struct OSVAlarmQueue {
    struct OSVAlarm* head;
    struct OSVAlarm* tail;
};

extern "C" {
u16 OSi_UseAlarm;
OSAlarmQueue OSi_AlarmQueue;
u16 OSi_UseVAlarm;
s32 OSi_PreviousVCount;                 // only set here, like the next one: what would use them isn't in the game
s32 OSi_VFrameCount;
OSVAlarmQueue OSi_VAlarmQueue;
}

void OS_InitAlarm()
{
    if (OSi_UseAlarm)
        return;
    OSi_UseAlarm = true;
    OSi_SetTimerReserved(OSi_ALARM_TIMER);
    OSi_AlarmQueue.head = NULL;
    OSi_AlarmQueue.tail = NULL;
    OS_DisableIrqMask(OS_IE_TIMER(OSi_ALARM_TIMER));
}

void OS_InitVAlarm()
{
    if (OSi_UseVAlarm)
        return;
    OSi_UseVAlarm = true;
    OSi_VAlarmQueue.head = NULL;
    OSi_VAlarmQueue.tail = NULL;
    OS_DisableIrqMask(OS_IE_V_COUNT);
    OSi_VFrameCount = 0;
    OSi_PreviousVCount = 0;
}
