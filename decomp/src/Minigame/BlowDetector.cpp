// ov127
#include "Math/Math.hpp"
#include "Minigame/BlowDetector.hpp"
#include "Minigame/Microphone.hpp"
#include "Nitro/Mi.hpp"

namespace Minigame {
namespace BlowDetector {

#define CPU_CLOCK 33513982              // cycles per second

#define SAMPLE_COUNT 1024               // the newest ones, that it looks at
#define MIDDLE 127                      // silence, of unsigned samples
#define MIN_LOUDNESS 30                 // quieter: no waves are looked for
#define CLIPPED_LOUDNESS 125
#define NO_WAVE 9999

#define BAND_COUNT 4                    // for the waves' lengths, each 25 samples wide at 8000 Hz
#define MIN_FREQUENCY 100               // waves per second, about
#define TOP_FREQUENCY 1883              // from there on: the strongest wind
#define STRICTNESS_COUNT 3
#define RULE_COUNT 13
#define NO_END 0x7FFFFFFF

// What wind looks like. Which rule counts depends on the frequency; each begins where the one before it ends.
struct Rule {
    s32 endFrequency;
    u8 minLoudness;                     // 0 to 127
    u8 maxLoudness;
    u8 minWaves[BAND_COUNT];            // of each length
    u8 maxWaves[BAND_COUNT];
    s16 minLongest;                     // wave, in samples at 8000 Hz
    s16 maxLongest;
    s16 minClipped;                     // samples
};

static const Rule rules[STRICTNESS_COUNT][RULE_COUNT] = {
    {  // LOOSE
        { 200, 30, 255, { 1, 1, 0, 0 }, { 13, 14, 7, 7 }, 80, 600, 0 },
        { 300, 40, 255, { 6, 1, 0, 0 }, { 20, 17, 6, 4 }, 79, 500, 0 },
        { 400, 50, 255, { 20, 1, 0, 0 }, { 40, 19, 5, 3 }, 61, 400, 0 },
        { 500, 80, 255, { 22, 6, 0, 0 }, { 89, 18, 4, 3 }, 35, 400, 0 },
        { 600, 100, 100, { 41, 1, 0, 0 }, { 109, 14, 4, 1 }, 30, 400, 1 },
        { 700, 127, 127, { 61, 1, 0, 0 }, { 130, 14, 3, 0 }, 30, 400, 6 },
        { 800, 127, 127, { 66, 1, 0, 0 }, { 142, 14, 1, 0 }, 15, 200, 7 },
        { 900, 127, 127, { 76, 1, 0, 0 }, { 150, 9, 1, 0 }, 15, 125, 7 },
        { 1100, 127, 127, { 90, 0, 0, 0 }, { 160, 7, 1, 0 }, 20, 115, 8 },
        { 1300, 127, 127, { 120, 0, 0, 0 }, { 169, 4, 1, 0 }, 32, 100, 9 },
        { 1500, 127, 127, { 150, 0, 0, 0 }, { 190, 2, 0, 0 }, 32, 100, 15 },
        { 1883, 127, 127, { 180, 0, 0, 0 }, { 255, 2, 0, 0 }, 28, 100, 28 },
        { NO_END, 127, 127, { 0, 0, 0, 0 }, { 255, 0, 0, 0 }, 29, 100, 28 }
    },
    {  // NORMAL
        { 200, 70, 255, { 1, 1, 0, 0 }, { 9, 14, 7, 7 }, 80, 600, 0 },
        { 300, 90, 255, { 9, 2, 1, 0 }, { 32, 14, 6, 4 }, 79, 500, 0 },
        { 400, 100, 255, { 20, 2, 1, 0 }, { 40, 19, 5, 3 }, 61, 400, 0 },
        { 500, 115, 255, { 22, 6, 0, 0 }, { 89, 18, 4, 3 }, 35, 400, 0 },
        { 600, 127, 127, { 41, 1, 0, 0 }, { 109, 14, 4, 1 }, 30, 400, 1 },
        { 700, 127, 127, { 61, 1, 0, 0 }, { 130, 14, 3, 0 }, 30, 400, 6 },
        { 800, 127, 127, { 66, 1, 0, 0 }, { 142, 14, 1, 0 }, 15, 200, 7 },
        { 900, 127, 127, { 76, 1, 0, 0 }, { 150, 9, 1, 0 }, 15, 125, 7 },
        { 1100, 127, 127, { 90, 0, 0, 0 }, { 160, 7, 1, 0 }, 20, 115, 8 },
        { 1300, 127, 127, { 120, 0, 0, 0 }, { 169, 4, 1, 0 }, 32, 100, 9 },
        { 1500, 127, 127, { 150, 0, 0, 0 }, { 190, 2, 0, 0 }, 32, 100, 15 },
        { 1883, 127, 127, { 180, 0, 0, 0 }, { 255, 2, 0, 0 }, 28, 100, 28 },
        { NO_END, 127, 127, { 0, 0, 0, 0 }, { 255, 0, 0, 0 }, 29, 100, 28 }
    },
    {  // STRICT
        { 200, 70, 255, { 5, 3, 1, 1 }, { 9, 14, 7, 7 }, 80, 600, 0 },
        { 300, 90, 255, { 14, 2, 1, 0 }, { 32, 6, 5, 4 }, 79, 500, 0 },
        { 400, 100, 255, { 24, 2, 1, 0 }, { 40, 19, 4, 2 }, 65, 400, 0 },
        { 500, 127, 127, { 31, 1, 0, 0 }, { 89, 18, 4, 1 }, 35, 400, 7 },
        { 600, 127, 127, { 41, 1, 0, 0 }, { 109, 14, 1, 1 }, 30, 400, 5 },
        { 700, 127, 127, { 66, 1, 0, 0 }, { 130, 14, 0, 0 }, 30, 400, 6 },
        { 800, 127, 127, { 66, 1, 0, 0 }, { 142, 14, 0, 0 }, 15, 200, 7 },
        { 900, 127, 127, { 76, 1, 0, 0 }, { 150, 9, 0, 0 }, 15, 100, 7 },
        { 1100, 127, 127, { 90, 0, 0, 0 }, { 160, 7, 0, 0 }, 15, 100, 8 },
        { 1300, 127, 127, { 120, 0, 0, 0 }, { 169, 4, 1, 0 }, 13, 100, 9 },
        { 1500, 127, 127, { 150, 0, 0, 0 }, { 190, 2, 0, 0 }, 13, 100, 15 },
        { 1883, 127, 127, { 180, 0, 0, 0 }, { 255, 2, 0, 0 }, 9, 100, 28 },
        { NO_END, 127, 127, { 0, 0, 0, 0 }, { 255, 0, 0, 0 }, 5, 100, 28 }
    }
};

static u8 strictness = NORMAL;

u8 strength;
s32 lastLoudness;                       // nothing reads these four
static const MICAutoParam* param;
BOOL isDetecting;
static s32 blowingFrames;
s32 lastFrequency;
static u8 waveCounts[BAND_COUNT];
s32 lastClippedCount;
s32 lastLongestWave;

void setup(const MICAutoParam* param);
u8 detectBlow();
s32 getLoudness(s32 sample);
s32 limitSample12(s32 sample);
s32 limitSample(s32 sample);

u8 detect()
{
    return detectBlow();
}

void setup()
{
    setup(Microphone::getParam());
}

static inline void measure(s32 loudness, s32& loudest, s32& clippedCount)
{
    if (loudness >= CLIPPED_LOUDNESS)
        clippedCount++;
    if (loudness > loudest)
        loudest = loudness;
}

static inline s32 getValue(u8 sample)
{
    return param->type == MIC_SAMPLING_TYPE_8BIT ? limitSample(sample) : (s8)sample + MIDDLE;
}

static inline s32 getSampleLoudness(u8 sample)
{
    return param->type == MIC_SAMPLING_TYPE_8BIT ? getLoudness(limitSample(sample)) : MATH_ABS((s8)sample);
}

// Waves longer than all bands aren't counted: the game has a case for them, but only behind its loop's end.
static inline void countWave(u32 length, u32 bandWidth)
{
    for (s32 i = 0; i < BAND_COUNT; i++) {
        if (length > i * bandWidth && length <= (i + 1) * bandWidth) {
            waveCounts[i]++;
            break;
        }
    }
}

static inline bool isWind(s32 frequency, s32 loudness, s32 longest, s32 clippedCount)
{
    if (strictness >= STRICTNESS_COUNT)
        return false;
    const Rule* rule = rules[strictness];
    while (frequency >= rule->endFrequency)
        rule++;

    if (loudness < rule->minLoudness || loudness > rule->maxLoudness)
        return false;
    for (s32 i = 0; i < BAND_COUNT; i++) {
        if (waveCounts[i] < rule->minWaves[i] || waveCounts[i] > rule->maxWaves[i])
            return false;
    }
    return longest >= rule->minLongest && longest <= rule->maxLongest && clippedCount >= rule->minClipped;
}

u8 detectBlow()
{
    s32 waveCount = 0;
    s32 lastValue = 0;
    s32 loudest = 0;
    s32 clippedCount = 0;
    s32 lastWave = NO_WAVE;
    s32 crossingCount = 0;
    s32 longest = 0;
    s32 neededFrames = 2;

    s32 size = param->size;
    u32 rate = CPU_CLOCK / param->rate;
    u32 bandWidth = rate * 25 / 8000;
    if (!isDetecting)
        return 0;

    // The recording goes around in its buffer: the newest samples are before the position, the ones before them at the end.
    s32 count = size > SAMPLE_COUNT ? SAMPLE_COUNT : size;
    u8* last = (u8*)MIC_GetLastSamplingAddress();
    u8* buffer = (u8*)param->buffer;
    u32 position = last - buffer;

    // How loud the newest eighth is.
    s32 newest = count / 8;
    if (position >= (u32)newest) {
        u32 i = position - newest;
        DC_InvalidateRange(buffer + i, position);
        for (; i < position; i++) {
            // The wrong limit, a mistake of the game: 255 stays and counts as -128, not as 127.
            if (param->type == MIC_SAMPLING_TYPE_8BIT)
                measure(getLoudness(limitSample12(buffer[i])), loudest, clippedCount);
            else
                measure(MATH_ABS((s8)buffer[i]), loudest, clippedCount);
        }
    } else {
        s32 i = size - (newest - position);
        DC_InvalidateRange(buffer + i, count);
        for (; i < size; i++)
            measure(getSampleLoudness(buffer[i]), loudest, clippedCount);
        DC_InvalidateRange(buffer, position);
        for (u32 j = 0; j < position; j++)
            measure(getSampleLoudness(buffer[j]), loudest, clippedCount);
    }

    for (s32 i = 0; i < BAND_COUNT; i++)
        waveCounts[i] = 0;

    // A wave begins where the values rise above the middle.
    s32 i = position > (u32)count ? size : (s32)(size - (count - position));
    for (; i < size; i++) {
        s32 value = getValue(buffer[i]);
        if (loudest <= MIN_LOUDNESS)
            continue;
        if (value > MIDDLE && lastValue <= MIDDLE) {
            crossingCount++;
            if (lastWave != NO_WAVE && crossingCount >= 3) {
                s32 length = i - lastWave;
                if (length > longest)
                    longest = length;
                countWave(length, bandWidth);
            }
            waveCount++;
            lastWave = i;
        }
        lastValue = value;
    }

    u32 start = position > (u32)count ? position - count : 0;
    lastWave = lastWave != NO_WAVE ? lastWave - size : start;
    for (u32 j = start; j < position; j++) {
        s32 value = getValue(buffer[j]);
        if (loudest <= MIN_LOUDNESS)
            continue;
        if (value > MIDDLE && lastValue <= MIDDLE) {
            waveCount++;
            s32 length = j - lastWave;
            lastWave = j;
            if (length > longest)
                longest = length;
            countWave(length, bandWidth);
        }
        lastValue = value;
    }

    // As if it had been SAMPLE_COUNT samples, 8000 in a second.
    s32 factor = SAMPLE_COUNT / (count / 10);
    clippedCount = clippedCount * factor / 10;
    s32 frequency = waveCount * 8 * factor / 10;
    for (s32 k = 0; k < BAND_COUNT; k++)
        waveCounts[k] = waveCounts[k] * factor / 10;
    longest = longest * (8000 / (rate / 10)) / 10;

    lastLoudness = loudest;
    lastFrequency = frequency;
    lastClippedCount = clippedCount;
    lastLongestWave = longest;
    strength = 0;

    bool isBlowing = false;
    s32 limitedFrequency = 0;
    if (frequency >= MIN_FREQUENCY) {
        getSampleLoudness(*last);       // the game doesn't use it either
        limitedFrequency = frequency > TOP_FREQUENCY ? TOP_FREQUENCY : frequency;
        isBlowing = isWind(frequency, loudest, longest, clippedCount);
        if (strictness == LOOSE)
            neededFrames = 1;
    }

    if (isBlowing) {
        if (blowingFrames >= neededFrames)
            strength = limitedFrequency >= TOP_FREQUENCY ? 255 : limitedFrequency / 7 - 13;
        else
            blowingFrames++;
    } else {
        blowingFrames = 0;
    }
    return strength;
}

void setStrictness(u8 newStrictness)
{
    strictness = newStrictness;
}

void turnOff()
{
    if (!isDetecting)
        return;
    isDetecting = false;
    strength = 0;
    blowingFrames = 0;
}

BOOL isOn()
{
    return isDetecting;
}

void turnOn()
{
    isDetecting = true;
}

void setup(const MICAutoParam* newParam)
{
    param = newParam;
    isDetecting = true;
    strength = 0;
    blowingFrames = 0;
    for (s32 i = 0; i < BAND_COUNT; i++)
        waveCounts[i] = 0;
}

// Of an unsigned sample.
s32 getLoudness(s32 sample)
{
    if (sample > MIDDLE && sample <= 2 * MIDDLE)
        return sample - MIDDLE;
    return MIDDLE - sample;
}

// So that both sides of the middle go equally far: for 12 bits, which are the upper ones of 16.
s32 limitSample12(s32 sample)
{
    if (sample == 0xFFF0)
        sample = 0xFFE0;
    return sample;
}

s32 limitSample(s32 sample)
{
    if (sample == 0xFF)
        sample = 0xFE;
    return sample;
}

}
}
