#include "Nitro/CardInternal.hpp"
#include "Nitro/GxInternal.hpp"
#include "Nitro/MiInternal.hpp"

#define REG_WRAM_BANK (*(volatile u8*)0x04000247)

extern "C" void MI_SetWramBank(s32 banks);

// The 32 KB that either processor can have.
void MI_SetWramBank(s32 banks)
{
    REG_WRAM_BANK = banks;
}

static inline void waitForDma(u32 channel)
{
    while (REG_DMA_CONTROL(channel) & MI_DMA_ENABLE) {
    }
}

void MI_DmaCopy32Async(u32 channel, const void* from, void* to, u32 size, MIDmaCallback callback, void* arg)
{
    MIi_CheckDma0SourceAddress(channel, from, size, 0);
    if (size == 0) {
        if (callback != NULL)
            callback(arg);
        return;
    }
    MI_WaitDma(channel);
    u32 control = MI_DMA_ENABLE | MI_DMA_32BIT | MI_DMA_COUNT_32(size);
    if (callback != NULL) {
        OSi_EnterDmaCallback(channel, callback, arg);
        control |= MI_DMA_IRQ;
    }
    MIi_DmaSetParams(channel, from, to, control);
}

void MI_DmaFill32Async(u32 channel, void* to, u32 value, u32 size, MIDmaCallback callback, void* arg)
{
    if (size == 0) {
        if (callback != NULL)
            callback(arg);
        return;
    }
    MI_WaitDma(channel);
    u32 control = MI_DMA_ENABLE | MI_DMA_32BIT | MI_DMA_FROM_FIXED | MI_DMA_COUNT_32(size);
    if (callback != NULL) {
        OSi_EnterDmaCallback(channel, callback, arg);
        control |= MI_DMA_IRQ;
    }
    u32 state = OS_DisableInterrupts();
    REG_DMA_FILL(channel) = value;
    MIi_DmaSetParams_noInt(channel, &REG_DMA_FILL(channel), to, control);
    OS_RestoreInterrupts(state);
}

void MI_DmaCopy16(u32 channel, const void* from, void* to, u32 size)
{
    if (size == 0)
        return;
    MIi_CheckDma0SourceAddress(channel, from, size, 0);
    waitForDma(channel);
    MIi_DmaSetParams_wait(channel, from, to, MI_DMA_ENABLE | MI_DMA_COUNT_16(size));
    waitForDma(channel);
}

void MI_DmaCopy32(u32 channel, const void* from, void* to, u32 size)
{
    MIi_CheckDma0SourceAddress(channel, from, size, 0);
    if (size == 0)
        return;
    waitForDma(channel);
    MIi_DmaSetParams_wait(channel, from, to, MI_DMA_ENABLE | MI_DMA_32BIT | MI_DMA_COUNT_32(size));
    waitForDma(channel);
}

void MI_DmaFill32(u32 channel, void* to, u32 value, u32 size)
{
    if (size == 0)
        return;
    waitForDma(channel);
    u32 state = OS_DisableInterrupts();
    REG_DMA_FILL(channel) = value;
    MIi_DmaSetParams_wait_noInt(channel, &REG_DMA_FILL(channel), to,
                                MI_DMA_ENABLE | MI_DMA_32BIT | MI_DMA_FROM_FIXED | MI_DMA_COUNT_32(size));
    OS_RestoreInterrupts(state);
    waitForDma(channel);
}

void MIi_DMAFastCallback(void*)
{
    MIi_GXCommandDma.isBusy = false;
    if (MIi_GXCommandDma.callback != NULL)
        MIi_GXCommandDma.callback(MIi_GXCommandDma.arg);
}

// The hardware waits for room in the FIFO by itself, and no other channel may start by itself in the meantime.
void MI_SendGXCommandAsyncFast(u32 channel, const void* from, u32 size, MIDmaCallback callback, void* arg)
{
    if (size == 0) {
        if (callback != NULL)
            callback(arg);
        return;
    }
    while (MIi_GXCommandDma.isBusy) {
    }
    MIi_GXCommandDma.isBusy = true;
    MIi_GXCommandDma.channel = channel;
    MIi_GXCommandDma.callback = callback;
    MIi_GXCommandDma.arg = arg;
    MIi_CheckAnotherAutoDMA(channel, MI_DMA_TIMING_GXFIFO);
    MIi_CheckDma0SourceAddress(channel, from, size, 0);
    MI_WaitDma(channel);
    OSi_EnterDmaCallback(channel, MIi_DMAFastCallback, NULL);
    MIi_DmaSetParams(channel, from, &REG_GXFIFO, MI_DMA_ENABLE | MI_DMA_IRQ | MI_DMA_TIMING_GXFIFO | MI_DMA_32BIT
                     | MI_DMA_TO_FIXED | MI_DMA_COUNT_32(size));
}
