#include "Nitro/SndInternal.hpp"

// Sound that the program writes into a buffer while it plays. Nothing in the game opens such a stream.

struct NNSiSndStrmChannel {             // a hardware channel's own settings
    u32 unk0;
    s32 decibel;
};

extern "C" {
void NNSi_SndStrmFree(NNSSndStrm* stream);
void NNSi_SndStrmForceStop(NNSSndStrm* stream);

NNSFndList NNSi_SndStrms;
NNSiSndStrmChannel NNSi_SndStrmChannels[SND_CHANNEL_COUNT];
}

void NNSi_SndStrmFree(NNSSndStrm* stream)
{
    NNS_SndFreeAlarm(stream->alarm);
    NNS_FndRemoveListObject(&NNSi_SndStrms, stream);
    stream->isActive = false;
}

void NNSi_SndStrmForceStop(NNSSndStrm* stream)
{
    if (stream->isStarted) {
        SND_StopTimer(stream->channels, 0, 1 << stream->alarm, 0);
        PM_DeletePreSleepCallback(&stream->preSleep);
        PM_DeletePostSleepCallback(&stream->postSleep);
        stream->isStarted = false;
        u32 tag = SND_GetCurrentCommandTag();
        SND_FlushCommand(SND_COMMAND_BLOCK);
        SND_WaitForCommandProc(tag);
    }
    NNSi_SndStrmFree(stream);
}

void NNS_SndStrmSetVolume(NNSSndStrm* stream, s32 decibel)
{
    stream->decibel = decibel;
    for (s32 i = 0; i < stream->channelCount; i++) {
        u8 channel = stream->channelNos[i];
        u16 volume = SND_CalcChannelVolume(stream->decibel + NNSi_SndStrmChannels[channel].decibel);
        SND_SetChannelVolume(1 << channel, volume & 0xFF, volume >> 8);
    }
}

void NNS_SndStrmStop(NNSSndStrm* stream)
{
    if (stream->isActive)
        NNSi_SndStrmForceStop(stream);
}

void NNS_SndStrmStart(NNSSndStrm* stream)
{
    SND_StartTimer(stream->channels, 0, 1 << stream->alarm, 0);
    if (stream->isStarted)
        return;
    PM_PrependPreSleepCallback(&stream->preSleep);
    PM_AppendPostSleepCallback(&stream->postSleep);
    stream->isStarted = true;
}

void NNS_SndStrmFreeChannel(NNSSndStrm* stream)
{
    if (stream->channels == 0)
        return;
    NNS_SndUnlockChannel(stream->channels);
    stream->channels = 0;
    stream->channelCount = 0;
}
