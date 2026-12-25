#include "Nitro/SndInternal.hpp"

BOOL NNSi_SndFaderIsFinished(const NNSSndFader* fader)
{
    return fader->counter >= fader->frames;
}

void NNSi_SndFaderUpdate(NNSSndFader* fader)
{
    if (fader->counter < fader->frames)
        fader->counter++;
}

s32 NNSi_SndFaderGet(const NNSSndFader* fader)
{
    if (fader->counter >= fader->frames)
        return fader->target;
    return fader->origin + fader->counter * (fader->target - fader->origin) / fader->frames;
}

void NNSi_SndFaderSet(NNSSndFader* fader, s32 target, s32 frames)
{
    fader->origin = NNSi_SndFaderGet(fader);
    fader->target = target;
    fader->frames = frames;
    fader->counter = 0;
}

void NNSi_SndFaderInit(NNSSndFader* fader)
{
    fader->origin = fader->target = 0;
    fader->counter = fader->frames = 0;
}
