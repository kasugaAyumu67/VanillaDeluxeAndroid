#include "Nitro/SndInternal.hpp"

// Changes what plays on its way to the speakers, with a capture.

#define EFFECT_NONE_YET (-1)
#define EFFECT_RATE 32000
#define EFFECT_BLOCKS 2
#define SURROUND_DECAY 0x3000
#define SURROUND_DELAY 2                // samples
#define HEADPHONE_DELAY 24

struct NNSiSndSamplePair {
    s32 left;
    s32 right;
};

struct NNSiSndOutputEffect;
typedef void (*NNSiSndEffectFunction)(s16* left, s16* right, u32 size, NNSiSndOutputEffect* effect);

struct NNSiSndOutputEffect {
    s32 type;                           // NNSSndCaptureOutputEffectType
    NNSiSndEffectFunction function;
    NNSSndCaptureCallback before;       // the program's own
    void* beforeArg;
    NNSSndCaptureCallback after;
    void* afterArg;
    union {                             // the end of the last block
        s32 surround[SURROUND_DELAY];
        NNSiSndSamplePair headphone[HEADPHONE_DELAY];
    };
};
CHECK_SIZEOF(NNSiSndOutputEffect, 0xD8);

extern "C" {
void NNSi_SndEffectMono(s16* left, s16* right, u32 size, NNSiSndOutputEffect* effect);
void NNSi_SndEffectHeadphone(s16* left, s16* right, u32 size, NNSiSndOutputEffect* effect);
void NNSi_SndEffectSurround(s16* left, s16* right, u32 size, NNSiSndOutputEffect* effect);
void NNSi_SndEffectNormal(s16* left, s16* right, u32 size, NNSiSndOutputEffect* effect);
void NNSi_SndDoOutputEffect(void* left, void* right, u32 size, SNDCaptureFormat format, void* arg);

NNSiSndOutputEffect NNSi_SndOutputEffect = { EFFECT_NONE_YET, NULL, NULL, NULL, NULL, NULL, { { 0 } } };
}

static inline s16 clampSample(s32 value)
{
    if (value < -0x8000)
        value = -0x8000;
    else if (value > 0x7FFF)
        value = 0x7FFF;
    return value;
}

void NNSi_SndEffectMono(s16* left, s16* right, u32 size, NNSiSndOutputEffect*)
{
    for (u32 i = 0; i < size / 2; i++)
        left[i] = (left[i] + right[i] + 1) >> 1;
    MIi_CpuCopyFast(left, right, size);
}

// Each ear also hears the other side, a little later and with a quarter of the strength.
void NNSi_SndEffectHeadphone(s16* left, s16* right, u32 size, NNSiSndOutputEffect* effect)
{
    NNSiSndSamplePair* delayed = effect->headphone;
    u32 count = size / 2;
    s32 done = 0;
    while (count > (u32)(done + HEADPHONE_DELAY)) {
        for (s32 i = 0; i < HEADPHONE_DELAY; i++) {
            s32 newLeft = left[done + i] + delayed[i].left;
            s32 newRight = right[done + i] + delayed[i].right;
            left[done + i] = clampSample(newLeft);
            right[done + i] = clampSample(newRight);
            delayed[i].left = (newRight + 1) >> 2;
            delayed[i].right = (newLeft + 1) >> 2;
        }
        done += HEADPHONE_DELAY;
    }

    u32 rest = count - done;
    for (u32 i = 0; i < rest; i++) {
        s32 newLeft = left[done + i] + delayed[i].left;
        s32 newRight = right[done + i] + delayed[i].right;
        left[done + i] = clampSample(newLeft);
        right[done + i] = clampSample(newRight);
    }
    for (u32 i = 0; i < HEADPHONE_DELAY - rest; i++) {
        delayed[i].left = delayed[rest + i].left;
        delayed[i].right = delayed[rest + i].right;
    }
    for (u32 i = 0; i < rest; i++) {
        delayed[HEADPHONE_DELAY - rest + i].left = (right[done + i] + 1) >> 2;
        delayed[HEADPHONE_DELAY - rest + i].right = (left[done + i] + 1) >> 2;
    }
}

// What only one side has comes again a moment later, stronger there and against the other side.
void NNSi_SndEffectSurround(s16* left, s16* right, u32 size, NNSiSndOutputEffect* effect)
{
    u32 count = size / 2;
    s16 last[SURROUND_DELAY];
    for (s32 i = 0; i < SURROUND_DELAY; i++)
        last[i] = clampSample(left[count - SURROUND_DELAY + i] - right[count - SURROUND_DELAY + i]);

    s16* toLeft = &left[count - 1];
    s16* toRight = &right[count - 1];
    for (s16* end = &left[SURROUND_DELAY]; toLeft >= end; toLeft--, toRight--) {
        s32 difference = toLeft[-SURROUND_DELAY] - toRight[-SURROUND_DELAY];
        s32 newLeft = *toLeft + difference;
        s32 newRight = *toRight - difference;
        if (difference >= 0) {
            *toLeft = newLeft < 0x7FFF ? newLeft : 0x7FFF;
            *toRight = newRight > -0x8000 ? newRight : -0x8000;
        } else {
            *toLeft = newLeft > -0x8000 ? newLeft : -0x8000;
            *toRight = newRight < 0x7FFF ? newRight : 0x7FFF;
        }
    }
    for (s32 i = SURROUND_DELAY - 1; i >= 0; i--) {
        left[i] = clampSample(left[i] + effect->surround[i]);
        right[i] = clampSample(right[i] - effect->surround[i]);
    }
    for (s32 i = 0; i < SURROUND_DELAY; i++)
        effect->surround[i] = last[i];
}

void NNSi_SndEffectNormal(s16*, s16*, u32, NNSiSndOutputEffect*)
{
}

void NNSi_SndDoOutputEffect(void* left, void* right, u32 size, SNDCaptureFormat format, void* arg)
{
    NNSiSndOutputEffect* effect = (NNSiSndOutputEffect*)arg;
    if (effect->before != NULL)
        effect->before(left, right, size, format, effect->beforeArg);
    effect->function((s16*)left, (s16*)right, size, effect);
    if (effect->after != NULL)
        effect->after(left, right, size, format, effect->afterArg);
    DC_FlushRange(left, size);
    DC_FlushRange(right, size);
}

void NNS_SndCaptureChangeOutputEffect(NNSSndCaptureOutputEffectType type)
{
    NNSiSndOutputEffect& effect = NNSi_SndOutputEffect;
    if (type == effect.type)
        return;
    if (effect.type == NNS_SND_CAPTURE_OUTPUT_EFFECT_SURROUND)
        SNDi_SetSurroundDecay(0);

    u32 state = OS_DisableInterrupts();
    MI_CpuClear16(effect.headphone, sizeof(effect.headphone));
    effect.type = type;
    switch (type) {
    case NNS_SND_CAPTURE_OUTPUT_EFFECT_SURROUND:
        effect.function = NNSi_SndEffectSurround;
        break;
    case NNS_SND_CAPTURE_OUTPUT_EFFECT_HEADPHONE:
        effect.function = NNSi_SndEffectHeadphone;
        break;
    case NNS_SND_CAPTURE_OUTPUT_EFFECT_MONO:
        effect.function = NNSi_SndEffectMono;
        break;
    case NNS_SND_CAPTURE_OUTPUT_EFFECT_NORMAL:
    default:
        effect.function = NNSi_SndEffectNormal;
        break;
    }
    OS_RestoreInterrupts(state);

    if (type == NNS_SND_CAPTURE_OUTPUT_EFFECT_SURROUND)
        SNDi_SetSurroundDecay(SURROUND_DECAY);
}

void NNS_SndCaptureStopOutputEffect()
{
    if (NNSi_SndOutputEffect.type == NNS_SND_CAPTURE_OUTPUT_EFFECT_SURROUND)
        SNDi_SetSurroundDecay(0);
    NNS_SndCaptureStopEffect();
}

BOOL NNS_SndCaptureStartOutputEffect(void* buffer, u32 size, NNSSndCaptureOutputEffectType type)
{
    NNS_SndCaptureChangeOutputEffect(type);
    return NNS_SndCaptureStartEffect(buffer, size, SND_CAPTURE_PCM16, EFFECT_RATE, EFFECT_BLOCKS, NNSi_SndDoOutputEffect,
                                     &NNSi_SndOutputEffect);
}
