#include "Nitro/MiInternal.hpp"

static inline void setRegisters(u32 channel, const volatile void* from, volatile void* to, u32 control)
{
    REG_DMA_FROM(channel) = (u32)from;
    REG_DMA_TO(channel) = (u32)to;
    REG_DMA_CONTROL(channel) = control;
}

// Channel 0 has to do something harmless after its work.
static inline void finishDma0(u32 channel)
{
    if (channel == 0)
        setRegisters(channel, NULL, NULL, MI_DMA_ENABLE | MI_DMA_FROM_FIXED | MI_DMA_TO_FIXED | 1);
}

// Reading a register gives the hardware the time to start.
static inline void readTwice(const volatile u32& reg)
{
    u32 value = reg;
    value = reg;
    (void)value;
}

void MI_StopDma(u32 channel)
{
    u32 state = OS_DisableInterrupts();
    REG_DMA_CONTROL_H(channel) &= ~((MI_DMA_TIMING_MASK | MI_DMA_REPEAT) >> 16);
    REG_DMA_CONTROL_H(channel) &= ~(MI_DMA_ENABLE >> 16);
    readTwice(REG_DMA_CONTROL(channel));
    finishDma0(channel);
    OS_RestoreInterrupts(state);
}

s32 MI_IsDmaBusy(u32 channel)
{
    return (REG_DMA_CONTROL(channel) & MI_DMA_ENABLE) >> 31;
}

void MI_HBlankDmaCopy16(u32 channel, const void* from, void* to, u32 size)
{
    MIi_CheckAnotherAutoDMA(channel, MI_DMA_TIMING_H_BLANK);
    MIi_CheckDma0SourceAddress(channel, from, size, 0);
    if (size == 0)
        return;
    MI_WaitDma(channel);
    MIi_DmaSetParams(channel, from, to, MI_DMA_ENABLE | MI_DMA_TIMING_H_BLANK | MI_DMA_REPEAT | MI_DMA_TO_RELOAD
                     | MI_DMA_COUNT_16(size));
}

// Two that start by themselves at different times would get in each other's way, except those for the two blanks.
void MIi_CheckAnotherAutoDMA(u32 channel, u32 timing)
{
    for (u32 i = 0; i < 3; i++) {
        if (i == channel)
            continue;
        u32 control = REG_DMA_CONTROL(i);
        if (!(control & MI_DMA_ENABLE))
            continue;
        u32 other = control & MI_DMA_TIMING_MASK;
        if (other == timing)
            continue;
        if (other == MI_DMA_TIMING_V_BLANK && timing == MI_DMA_TIMING_H_BLANK)
            continue;
        if (other == MI_DMA_TIMING_H_BLANK && timing == MI_DMA_TIMING_V_BLANK)
            continue;
        if (other != 0)
            OS_Terminate();
    }
}

void MI_WaitDma(u32 channel)
{
    u32 state = OS_DisableInterrupts();
    while (REG_DMA_CONTROL(channel) & MI_DMA_ENABLE) {
    }
    finishDma0(channel);
    OS_RestoreInterrupts(state);
}

// Channel 0 can't read from the hardware's registers or a cartridge.
static inline bool isForbiddenForDma0(u32 address)
{
    u32 region = address & 0xFF000000;
    return region == 0x04000000 || region >= 0x08000000;
}

void MIi_CheckDma0SourceAddress(u32 channel, const void* from, u32 size, u32 direction)
{
    if (channel != 0)
        return;
    u32 end = (u32)from;
    if (direction == 0)
        end += size;
    else if (direction == MI_DMA_FROM_DOWN)
        end -= size;
    if (isForbiddenForDma0((u32)from) || isForbiddenForDma0(end))
        OS_Terminate();
}

void MIi_DmaSetParams(u32 channel, const volatile void* from, volatile void* to, u32 control)
{
    u32 state = OS_DisableInterrupts();
    setRegisters(channel, from, to, control);
    OS_RestoreInterrupts(state);
}

void MIi_DmaSetParams_wait_noInt(u32 channel, const volatile void* from, volatile void* to, u32 control)
{
    setRegisters(channel, from, to, control);
    readTwice(REG_DMA_FROM(0));
    finishDma0(channel);
}

void MIi_DmaSetParams_noInt(u32 channel, const volatile void* from, volatile void* to, u32 control)
{
    setRegisters(channel, from, to, control);
}

void MIi_DmaSetParams_wait(u32 channel, const volatile void* from, volatile void* to, u32 control)
{
    u32 state = OS_DisableInterrupts();
    setRegisters(channel, from, to, control);
    readTwice(REG_DMA_FROM(0));
    finishDma0(channel);
    OS_RestoreInterrupts(state);
}
