#include "Nitro/Snd.hpp"

// What NNS_SndInit has the power manager call around the console's sleep.

extern "C" {
void NNSi_SndPreSleep(void* arg);
void NNSi_SndPostSleep(void* arg);
void NNSi_SndCaptureBeginSleep();
void NNSi_SndCaptureEndSleep();

void NNSi_SndPostSleep(void* arg)
{
    NNSi_SndCaptureEndSleep();
}

// The other processor must have done all that it was told before it sleeps.
void NNSi_SndPreSleep(void* arg)
{
    NNSi_SndCaptureBeginSleep();
    SND_StopTimer(0, 0, 0, 0);
    u32 tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(SND_COMMAND_BLOCK);
    SND_WaitForCommandProc(tag);
}
}
