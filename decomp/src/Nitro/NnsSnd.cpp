#include "Nitro/SndInternal.hpp"

extern "C" {
void NNSi_SndPreSleep(void* arg);
void NNSi_SndPostSleep(void* arg);

u8 NNSi_SndUnusedLimit;                        // only set, like the next one
BOOL NNSi_SndUnusedFlag;
BOOL NNSi_SndIsInitialized;
PMSleepCallbackInfo NNSi_SndPreSleepInfo;
PMSleepCallbackInfo NNSi_SndPostSleepInfo;
}

// Once a frame.
void NNS_SndMain()
{
    while (SND_RecvCommandReply(0) != NULL) {
    }
    NNSi_SndPlayerMain();
    NNSi_SndCaptureMain();
    NNSi_SndArcStrmMain();
    SND_FlushCommand(0);
}

void NNS_SndInit()
{
    if (NNSi_SndIsInitialized)
        return;
    NNSi_SndIsInitialized = true;
    SND_Init();
    NNSi_SndPreSleepInfo.function = NNSi_SndPreSleep;
    NNSi_SndPreSleepInfo.arg = NULL;
    NNSi_SndPostSleepInfo.function = NNSi_SndPostSleep;
    NNSi_SndPostSleepInfo.arg = NULL;
    PM_PrependPreSleepCallback(&NNSi_SndPreSleepInfo);
    PM_AppendPostSleepCallback(&NNSi_SndPostSleepInfo);
    NNSi_SndInitResourceMgr();
    NNSi_SndCaptureInit();
    NNSi_SndPlayerInit();
    NNSi_SndUnusedLimit = 0xFF;
    NNSi_SndUnusedFlag = true;
}
