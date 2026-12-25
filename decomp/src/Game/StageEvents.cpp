#include "Game/Stage.hpp"
#include "Sound/SND.hpp"

u64 Stage::events;
u8 Stage::eventTimerFlags[64];
s32 Stage::eventTimers[64];

namespace Stage {

#define EVENT_COUNT 64
#define SWITCH_BGM 0x12
#define TICK_SFX 0x10
#define LAST_TICK_SFX 0x11

static inline void endTimer(s32 event)
{
    if (eventTimerFlags[event] & EVENT_TURNS_ON)
        events |= 1ULL << event;
    else
        events &= ~(1ULL << event);
}

static inline void clearEvents(s32 first, s32 last)
{
    for (s32 i = first; i <= last; i++) {
        eventTimers[i] = 0;
        events &= ~(1ULL << i);
        eventTimerFlags[i] = 0;
    }
}

void updateEventTimers()
{
    for (s32 i = 0; i < EVENT_COUNT; i++) {
        if (eventTimers[i] == 0)
            continue;
        eventTimers[i]--;
        s32 time = eventTimers[i];
        if (time == 0) {
            SND::stopRequestedBGM(SWITCH_BGM);
            endTimer(i);
        } else if (eventTimerFlags[i] & EVENT_TICKS) {
            if (time == 0x40 || time == 0x80 || time == 0xC0)
                SND::playSFX(LAST_TICK_SFX, NULL);
            else if ((time & 0x3F) == 0)
                SND::playSFX(TICK_SFX, NULL);
        }
    }
}

void endEventTimers()
{
    bool ended = false;
    for (s32 i = 0; i < EVENT_COUNT; i++) {
        if (eventTimers[i] == 0)
            continue;
        eventTimers[i] = 0;
        endTimer(i);
        ended = true;
        eventTimerFlags[i] = 0;
    }
    if (!ended)
        return;
    if (SND::pendingSeqCount > 1)
        SND::pendingSeqCount = 1;
    SND::stopRequestedBGM(SWITCH_BGM);
}

void restartEvents(bool stageStarting)
{
    endEventTimers();
    clearEvents(8, 15);
    clearEvents(40, 63);
    u16 initial = stageBlocks.header->events;
    if (stageStarting)
        events = (events & ~0xFFFFULL) | initial;
    else
        events = (events & ~0xFF00ULL) | (initial & 0xFF00);
}

void resetEvents()
{
    events = 0;
    for (s32 i = 0; i < EVENT_COUNT; i++) {
        eventTimers[i] = 0;
        eventTimerFlags[i] = 0;
    }
}

}
