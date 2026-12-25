#include "Nitro/SndInternal.hpp"

// Who has the hardware's channels, its two captures and the other processor's alarms. A bit for each.

extern "C" {
u32 NNSi_SndLockedCaptures;
u32 NNSi_SndLockedAlarms;
u32 NNSi_SndLockedChannels;
}

void NNSi_SndInitResourceMgr()
{
    NNSi_SndLockedChannels = 0;
    NNSi_SndLockedCaptures = 0;
    NNSi_SndLockedAlarms = 0;
}

void NNS_SndFreeAlarm(s32 alarm)
{
    NNSi_SndLockedAlarms &= ~(1 << alarm);
}

s32 NNS_SndAllocAlarm()
{
    u32 bit = 1;
    for (s32 alarm = 0; alarm < SND_ALARM_COUNT; alarm++, bit <<= 1) {
        if (!(NNSi_SndLockedAlarms & bit)) {
            NNSi_SndLockedAlarms |= bit;
            return alarm;
        }
    }
    return -1;
}

void NNS_SndUnlockCapture(u32 captures)
{
    NNSi_SndLockedCaptures &= ~captures;
}

BOOL NNS_SndLockCapture(u32 captures)
{
    if (captures & NNSi_SndLockedCaptures)
        return false;
    NNSi_SndLockedCaptures |= captures;
    return true;
}

void NNS_SndUnlockChannel(u32 channels)
{
    if (channels == 0)
        return;
    SND_UnlockChannel(channels, 0);
    NNSi_SndLockedChannels &= ~channels;
}

BOOL NNS_SndLockChannel(u32 channels)
{
    if (channels == 0)
        return true;
    if (channels & NNSi_SndLockedChannels)
        return false;
    SND_LockChannel(channels, 0);
    NNSi_SndLockedChannels |= channels;
    return true;
}
