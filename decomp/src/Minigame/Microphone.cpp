// ov127
#include "Math/Math.hpp"
#include "Minigame/Microphone.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Pm.hpp"

namespace Minigame {
namespace Microphone {

#define CPU_CLOCK 33513982              // cycles per second
#define CACHE_LINE 32

struct State {
    MICAutoParam param;
    s16 peakIndex;                      // of the last frame's samples
    s16 peak;
    void* samples;
    u16 maxSamples;
    u16 sampleCount;
    BOOL isRecording;
    BOOL isSetUp;
    u32 measurements;
    u8* readPosition;
    u32 gain;
    bool clearsPeak;                    // when it begins to be muted
    u8 mutedFrames;                     // 255: until something changes it. Nothing ever sets the two
};

static State state;

const MICAutoParam* getParam()
{
    return state.isSetUp ? &state.param : NULL;
}

void setGain(u32 gain)
{
    if (state.gain == gain)
        return;
    if ((u8)gain > MAX_GAIN)
        gain = MAX_GAIN;
    PM_SetAmpGain(gain);
    state.gain = gain;
}

u16 update()
{
    if (state.mutedFrames != 0) {
        if (state.clearsPeak) {
            state.peakIndex = 0;
            state.peak = 0;
            state.clearsPeak = false;
        }
        if (state.mutedFrames != 255)
            state.mutedFrames--;
    } else if (state.isSetUp && state.isRecording && state.readPosition) {
        s16 peak = 0;
        s16 peakIndex = 0;
        s16 count = 0;
        u8* end = (u8*)MIC_GetLastSamplingAddress();
        DC_InvalidateRange((void*)((u32)state.readPosition & ~(CACHE_LINE - 1)), CACHE_LINE);

        s8* samples8 = (s8*)state.samples;
        s16* samples16 = (s16*)state.samples;
        s16 sample = 0;
        while (state.readPosition != end && count < state.maxSamples) {
            switch (state.param.type) {
            case MIC_SAMPLING_TYPE_8BIT:
            case MIC_SAMPLING_TYPE_SIGNED_8BIT:
                *samples8 = *(s8*)state.readPosition;
                state.readPosition += sizeof(s8);
                sample = *samples8++;
                break;
            case MIC_SAMPLING_TYPE_12BIT:
            case MIC_SAMPLING_TYPE_SIGNED_12BIT:
            case MIC_SAMPLING_TYPE_12BIT_FILTER_OFF:
            case MIC_SAMPLING_TYPE_SIGNED_12BIT_FILTER_OFF:
                *samples16 = *(s16*)state.readPosition;
                state.readPosition += sizeof(s16);
                sample = *samples16++;
                break;
            }

            if ((state.measurements & MEASURE_PEAK_INDEX) || (state.measurements & MEASURE_PEAK)) {
                s16 loudness = MATH_ABS(sample);
                if (loudness > peak) {
                    if (state.measurements & MEASURE_PEAK)
                        peak = loudness;
                    if (state.measurements & MEASURE_PEAK_INDEX)
                        peakIndex = count;
                }
            }

            count++;
            if (state.readPosition >= (u8*)state.param.buffer + state.param.size)
                state.readPosition = (u8*)state.param.buffer;
            if (((u32)state.readPosition & (CACHE_LINE - 1)) == 0)
                DC_InvalidateRange(state.readPosition, CACHE_LINE);
        }

        // What was too much for this time is skipped.
        if (end && state.readPosition != end)
            state.readPosition = end;
        state.peak = peak;
        state.peakIndex = peakIndex;
        state.sampleCount = count;
    } else {
        state.sampleCount = 0;
        state.peakIndex = 0;
        state.peak = 0;
    }
    return state.sampleCount;
}

void stop()
{
    if (!state.isRecording)
        return;
    MIC_StopAutoSampling();
    state.isRecording = false;
}

MICResult start()
{
    if (state.isRecording)
        return MIC_RESULT_BUSY;
    MICResult result = MIC_StartAutoSampling(&state.param);
    state.isRecording = true;
    state.readPosition = (u8*)state.param.buffer;
    return result;
}

void setup(const Setup* setup)
{
    state.isSetUp = true;
    state.peak = 0;
    state.peakIndex = 0;
    state.sampleCount = 0;
    state.isRecording = false;
    state.samples = setup->samples;
    state.measurements = setup->measurements;
    state.maxSamples = setup->maxSamples;
    state.param.type = setup->type;
    state.param.buffer = setup->buffer;
    state.param.size = setup->bufferSize;
    state.param.rate = CPU_CLOCK / setup->frequency;
    state.param.isLooping = true;
    state.param.fullCallback = NULL;
}

void init()
{
    MIC_Init();
    PM_Init();
    PM_SetAmp(true);
    PM_SetAmpGain(2);
    state.gain = 2;
    state.isSetUp = false;
}

}
}
