#pragma once

// What the memory library's parts for the DMA hardware share.
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"

#define REG_DMA_FROM(channel) (*(volatile u32*)(0x040000B0 + (channel) * 12))
#define REG_DMA_TO(channel) (*(volatile u32*)(0x040000B4 + (channel) * 12))
#define REG_DMA_CONTROL_H(channel) (*(volatile u16*)(0x040000BA + (channel) * 12))
#define REG_DMA_FILL(channel) (*(volatile u32*)(0x040000E0 + (channel) * 4))      // a place for the value to fill with

// The rest of the control register: how many units in the low bits.
#define MI_DMA_IRQ 0x40000000
#define MI_DMA_32BIT 0x04000000
#define MI_DMA_REPEAT 0x02000000
#define MI_DMA_FROM_DOWN 0x00800000
#define MI_DMA_FROM_FIXED 0x01000000
#define MI_DMA_FROM_MASK 0x01800000
#define MI_DMA_TO_FIXED 0x00400000
#define MI_DMA_TO_RELOAD 0x00600000                 // goes up, and starts over with each repetition
#define MI_DMA_TIMING_CARD 0x28000000
#define MI_DMA_TIMING_GXFIFO 0x38000000
#define MI_DMA_COUNT_16(size) ((size) >> 1)
#define MI_DMA_COUNT_32(size) ((size) >> 2)

struct MIGXCommandDma {                 // what MI_SendGXCommandAsync is at
    volatile BOOL isBusy;
    u32 channel;
    const u8* from;
    u32 size;                           // still to go
    MIDmaCallback callback;
    void* arg;
    u32 fifoIrqCondition;               // for afterwards
    OSIrqFunction fifoIrqFunction;
};

extern "C" {
extern MIGXCommandDma MIi_GXCommandDma;

void MIi_DmaSetParams(u32 channel, const volatile void* from, volatile void* to, u32 control);
void MIi_DmaSetParams_wait(u32 channel, const volatile void* from, volatile void* to, u32 control);
void MIi_DmaSetParams_noInt(u32 channel, const volatile void* from, volatile void* to, u32 control);
void MIi_DmaSetParams_wait_noInt(u32 channel, const volatile void* from, volatile void* to, u32 control);
void MIi_CheckAnotherAutoDMA(u32 channel, u32 timing);
void MIi_CheckDma0SourceAddress(u32 channel, const void* from, u32 size, u32 direction);
void MIi_FIFOCallback();
void MIi_DMACallback(void* arg);
void MIi_DMAFastCallback(void* arg);
}
