#include "Nitro/SndInternal.hpp"

// The hardware records the left and the right side of what plays, each into a buffer. Channels 1 and 3 play the buffers
// again, one round later: that makes a reverb, or gives the program the time to change them.

#define CAPTURE_LEFT 0
#define CAPTURE_RIGHT 1
#define CAPTURES (1 << CAPTURE_LEFT | 1 << CAPTURE_RIGHT)
#define CHANNEL_LEFT 1
#define CHANNEL_RIGHT 3
#define CHANNELS (1 << CHANNEL_LEFT | 1 << CHANNEL_RIGHT)

#define CAPTURE_FIFO_SIZE 32                // bytes that the hardware keeps before it writes them
#define NO_ALARM (-1)
#define QUEUE_LENGTH 8
#define THREAD_STACK_SIZE 0x400

struct NNSiSndCapture {
    BOOL isActive;
    s32 type;                               // NNSSndCaptureType
    s32 format;                             // SNDCaptureFormat
    u8* left;
    u8* right;
    u32 size;
    u32 blockSize;                          // the callback gets the buffers in blocks
    s32 block;
    u32 lockedChannels;
    u32 channels;                           // that play the buffers
    u32 captures;
    s32 alarm;                              // NO_ALARM
    s32 blockCount;
    NNSSndCaptureCallback callback;
    void* arg;
    NNSSndFader fader;                      // of the reverb's volume
    BOOL isStopping;                        // when the fader is at its end
    s32 volume;
};
CHECK_SIZEOF(NNSiSndCapture, 0x54);

struct NNSiSndCaptureBlock {                // for the thread
    NNSiSndCapture* capture;
    u32 size;
    u32 offset;
    u8* left;
    u8* right;
};

extern "C" {
void NNSi_SndCaptureThreadProc(void* arg);
void NNSi_SndCaptureOnBlock(void* arg);

OSMessageQueue NNSi_SndCaptureQueue;
OSMessage NNSi_SndCaptureQueueMessages[QUEUE_LENGTH];
NNSiSndCapture NNSi_SndCapture;
NNSiSndCaptureBlock NNSi_SndCaptureBlocks[QUEUE_LENGTH];
OSThread NNS_SoundCaptureThread;

// These are in the CPU's own data memory.
BOOL NNSi_SndHasCaptureThread;
s32 NNSi_SndNextCaptureBlock;
u8 NNSi_SndCaptureStack[THREAD_STACK_SIZE];
}

static inline u32 getAlarmBit(s32 alarm)
{
    return alarm >= 0 ? 1 << alarm : 0;
}

static inline void callBack(const NNSiSndCapture* capture, u8* left, u8* right, u32 size)
{
    DC_InvalidateRange(left, size);
    DC_InvalidateRange(right, size);
    capture->callback(left, right, size, (SNDCaptureFormat)capture->format, capture->arg);
}

void NNSi_SndCaptureThreadProc(void*)
{
    while (true) {
        OSMessage message;
        OS_ReceiveMessage(&NNSi_SndCaptureQueue, &message, OS_MESSAGE_BLOCK);
        const NNSiSndCaptureBlock* block = (const NNSiSndCaptureBlock*)message;
        callBack(block->capture, block->left, block->right, block->size);
    }
}

// The alarm goes each time the hardware has written a block.
void NNSi_SndCaptureOnBlock(void* arg)
{
    NNSiSndCapture* capture = (NNSiSndCapture*)arg;
    u32 size = capture->blockSize;
    u32 offset = size * capture->block;
    u8* left = capture->left + offset;
    u8* right = capture->right + offset;
    if (NNSi_SndHasCaptureThread) {
        NNSiSndCaptureBlock* block = &NNSi_SndCaptureBlocks[NNSi_SndNextCaptureBlock];
        block->capture = capture;
        block->size = size;
        block->offset = offset;
        block->left = left;
        block->right = right;
        OS_SendMessage(&NNSi_SndCaptureQueue, block, OS_MESSAGE_NOBLOCK);
        if (++NNSi_SndNextCaptureBlock >= QUEUE_LENGTH)
            NNSi_SndNextCaptureBlock = 0;
    } else {
        callBack(capture, left, right, size);
    }
    capture->block++;
    if (capture->block >= capture->blockCount)
        capture->block = 0;
}

void NNSi_SndCaptureEndSleep()
{
    NNSiSndCapture& capture = NNSi_SndCapture;
    if (!capture.isActive)
        return;
    capture.block = 0;
    MI_CpuClear32(capture.left, capture.size);
    MI_CpuClear32(capture.right, capture.size);
    DC_FlushRange(capture.left, capture.size);
    DC_FlushRange(capture.right, capture.size);
    SND_StartTimer(capture.channels, capture.captures, getAlarmBit(capture.alarm), 0);
}

void NNSi_SndCaptureBeginSleep()
{
    if (!NNSi_SndCapture.isActive)
        return;
    SND_StopTimer(NNSi_SndCapture.channels, NNSi_SndCapture.captures, getAlarmBit(NNSi_SndCapture.alarm), 0);
    u32 tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(SND_COMMAND_BLOCK);
    SND_WaitForCommandProc(tag);
}

void NNSi_SndCaptureStop()
{
    NNSiSndCapture& capture = NNSi_SndCapture;
    if (!capture.isActive)
        return;
    bool hasAlarm = capture.alarm >= 0;
    SND_StopTimer(capture.channels, capture.captures, getAlarmBit(capture.alarm), 0);
    if (hasAlarm) {
        u32 tag = SND_GetCurrentCommandTag();
        SND_FlushCommand(SND_COMMAND_BLOCK);
        SND_WaitForCommandProc(tag);
        while (OS_ReceiveMessage(&NNSi_SndCaptureQueue, NULL, OS_MESSAGE_NOBLOCK)) {
        }
    }
    if (capture.captures != 0)
        NNS_SndUnlockCapture(capture.captures);
    if (capture.lockedChannels != 0)
        NNS_SndUnlockChannel(capture.lockedChannels);
    if (hasAlarm)
        NNS_SndFreeAlarm(capture.alarm);
    if (capture.type == NNSI_SND_CAPTURE_EFFECT)
        SND_SetOutputSelector(SND_OUTPUT_MIXER, SND_OUTPUT_MIXER, SND_CHANNEL_TO_MIXER, SND_CHANNEL_TO_MIXER);
    capture.isActive = false;
}

BOOL NNSi_SndCaptureStart(NNSSndCaptureType type, void* left, void* right, u32 size, SNDCaptureFormat format, s32 input,
                          s32 output, BOOL loop, s32 rate, s32 volume, s32 panLeft, s32 panRight, s32 blockCount,
                          NNSSndCaptureCallback callback, void* arg)
{
    DC_FlushRange(left, size);
    DC_FlushRange(right, size);

    bool isPcm8 = format == SND_CAPTURE_PCM8;
    s32 timer = SND_TIMER_CLOCK / rate;
    u32 alarmPeriod;
    u32 alarmDelay;
    if (callback != NULL) {
        // The alarm's clock is 32 times slower, and has to stay in step.
        timer = (timer + 16) & ~31;
        s32 ticksPerSample = timer >> 5;
        u32 samples = isPcm8 ? size : size / 2;
        u32 fifoSamples = isPcm8 ? CAPTURE_FIFO_SIZE : CAPTURE_FIFO_SIZE / 2;
        alarmPeriod = ticksPerSample * (samples / (u32)blockCount);
        alarmDelay = fifoSamples * ticksPerSample;
    }
    SNDWaveFormat waveFormat = isPcm8 ? SND_WAVE_PCM8 : SND_WAVE_PCM16;
    SNDCaptureFormat captureFormat = isPcm8 ? SND_CAPTURE_PCM8 : SND_CAPTURE_PCM16;
    u32 channels = type == NNSI_SND_CAPTURE_SAMPLING ? 0 : CHANNELS;

    s32 alarm = NO_ALARM;
    if (callback != NULL) {
        alarm = NNS_SndAllocAlarm();
        if (alarm < 0)
            return false;
    }
    if (!NNS_SndLockCapture(CAPTURES)) {
        if (alarm >= 0)
            NNS_SndFreeAlarm(alarm);
        return false;
    }
    if (!NNS_SndLockChannel(CHANNELS)) {
        if (alarm >= 0)
            NNS_SndFreeAlarm(alarm);
        NNS_SndUnlockCapture(CAPTURES);
        return false;
    }

    u32 words = size / 4;
    SND_SetupChannelPcm(CHANNEL_LEFT, waveFormat, left, loop ? SND_LOOP_REPEAT : SND_LOOP_ONCE, 0, words, volume, 0, timer, panLeft);
    SND_SetupCapture(CAPTURE_LEFT, captureFormat, left, words, loop, input, output);
    SND_SetupChannelPcm(CHANNEL_RIGHT, waveFormat, right, loop ? SND_LOOP_REPEAT : SND_LOOP_ONCE, 0, words, volume, 0, timer, panRight);
    SND_SetupCapture(CAPTURE_RIGHT, captureFormat, right, words, loop, input, output);
    if (alarm >= 0)
        SND_SetupAlarm(alarm, alarmPeriod + alarmDelay, alarmPeriod, NNSi_SndCaptureOnBlock, &NNSi_SndCapture);
    if (type == NNSI_SND_CAPTURE_EFFECT)
        SND_SetOutputSelector(SND_OUTPUT_CHANNEL_1, SND_OUTPUT_CHANNEL_3, SND_CHANNEL_NOT_TO_MIXER, SND_CHANNEL_NOT_TO_MIXER);
    SND_StartTimer(channels, CAPTURES, getAlarmBit(alarm), 0);

    NNSiSndCapture& capture = NNSi_SndCapture;
    capture.isActive = true;
    capture.type = type;
    capture.lockedChannels = CHANNELS;
    capture.channels = channels;
    capture.captures = CAPTURES;
    capture.alarm = alarm;
    capture.format = format;
    capture.left = (u8*)left;
    capture.right = (u8*)right;
    capture.size = size;
    capture.blockSize = size / (u32)blockCount;
    capture.block = 0;
    capture.blockCount = blockCount;
    capture.callback = callback;
    capture.arg = arg;
    capture.volume = volume;
    NNSi_SndFaderInit(&capture.fader);
    NNSi_SndFaderSet(&capture.fader, volume << NNSI_SND_FADER_SHIFT, 1);
    capture.isStopping = false;
    return true;
}

void NNSi_SndCaptureMain()
{
    NNSiSndCapture& capture = NNSi_SndCapture;
    if (!capture.isActive || capture.type != NNSI_SND_CAPTURE_REVERB)
        return;
    NNSi_SndFaderUpdate(&capture.fader);
    if (capture.isStopping && NNSi_SndFaderIsFinished(&capture.fader)) {
        NNSi_SndCaptureStop();
        return;
    }
    s32 volume = NNSi_SndFaderGet(&capture.fader) >> NNSI_SND_FADER_SHIFT;
    if (volume != capture.volume) {
        SND_SetChannelVolume(capture.channels, volume, 0);
        capture.volume = volume;
    }
}

void NNSi_SndCaptureInit()
{
    NNSi_SndHasCaptureThread = false;
    NNSi_SndCapture.isActive = false;
}

// Without it the callbacks run in the interrupt.
void NNS_SndCaptureCreateThread(u32 priority)
{
    if (NNSi_SndHasCaptureThread)
        return;
    NNSi_SndNextCaptureBlock = 0;
    OS_InitMessageQueue(&NNSi_SndCaptureQueue, NNSi_SndCaptureQueueMessages, QUEUE_LENGTH);
    OS_CreateThread(&NNS_SoundCaptureThread, NNSi_SndCaptureThreadProc, NULL, NNSi_SndCaptureStack + THREAD_STACK_SIZE,
                    THREAD_STACK_SIZE, priority);
    NNSi_SndHasCaptureThread = true;
    OS_WakeupThreadDirect(&NNS_SoundCaptureThread);
}

void NNS_SndCaptureStopEffect()
{
    if (NNSi_SndCapture.isActive && NNSi_SndCapture.type == NNSI_SND_CAPTURE_EFFECT)
        NNSi_SndCaptureStop();
}

BOOL NNS_SndCaptureStartEffect(void* buffer, u32 size, SNDCaptureFormat format, s32 rate, s32 blockCount,
                               NNSSndCaptureCallback callback, void* arg)
{
    NNS_SndCaptureStopEffect();
    if (NNSi_SndCapture.isActive)
        return false;
    MI_CpuClear32(buffer, size);
    DC_FlushRange(buffer, size);
    return NNSi_SndCaptureStart(NNSI_SND_CAPTURE_EFFECT, buffer, (u8*)buffer + size / 2, size / 2, format, 0, 0, true, rate, 127, 0,
                                127, blockCount, callback, arg);
}
